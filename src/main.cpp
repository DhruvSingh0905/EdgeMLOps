// src/main.cpp - Sentinel v5.0 (ONNX Production)
#include <iostream>
#include <thread>
#include <atomic>
#include <deque>
#include <cmath>
#include <iomanip>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <mutex>
#include <termios.h> 
#include <fcntl.h>
#include <cstdint>
#include <vector>
#include <cstring>
#include <numeric>
#include <fstream>
#include <onnxruntime_cxx_api.h> // <--- THE BRAIN IS BACK
#include <nlohmann/json.hpp>

using json = nlohmann::json;

#define PORT 50051
#define BUFFER_SIZE 1024
#define HISTORY_SIZE 50 

// --- 1. PROTOCOL ---
struct __attribute__((packed)) TelemetryPacket {
    uint32_t sync_word; uint64_t timestamp_ns;   
    float engine_rpm; float vehicle_speed_kmh; 
    uint8_t throttle_pos; uint8_t engine_load; uint8_t coolant_temp;    
    float oil_pressure_kpa; float battery_voltage; int8_t gear_position;    
    uint8_t padding[3]; uint32_t checksum;       
};

// --- 2. INTELLIGENCE STATE ---
struct AnalysisResult {
    std::string status = "NOMINAL       "; 
    std::string root_cause = "NONE";
    std::string trend = "STABLE";
    float deviation = 0.0f;
    bool is_critical = false;
};

struct AppData {
    float rpm=0, speed=0, oil=0, temp=0, volt=0;
    int thr=0, load=0, gear=0;
    AnalysisResult analysis;
    float anomaly_score = 0.0f;
    bool alert_visible = false;
};

struct AppState {
    std::mutex mtx;
    AppData data;
} state;

std::atomic<bool> running(true);
std::atomic<bool> ack_latch(false);
std::atomic<bool> has_data(false);

// --- 3. ONNX INFERENCE ENGINE ---
class NeuralEngine {
    Ort::Env env;
    Ort::Session session;
    std::vector<const char*> input_names = {"input"};
    std::vector<const char*> output_names = {"output"};
    std::vector<int64_t> input_dims = {1, 8};
    
    // Normalization Params
    std::vector<float> min_vals;
    std::vector<float> diff_vals;

public:
    NeuralEngine() : env(ORT_LOGGING_LEVEL_WARNING, "Sentinel"), session(nullptr) {
        // Load Config
        std::ifstream f("model_config.json");
        if(f.good()) {
            json data = json::parse(f);
            for (auto& x : data["min"]) min_vals.push_back(x);
            for (auto& x : data["diff"]) diff_vals.push_back(x);
        } else {
            // Fallback defaults if config missing (prevents crash)
            min_vals = {0, 0, 0, 0, 0, 0, 0, 0};
            diff_vals = {4000, 120, 100, 100, 120, 800, 30, 6};
        }

        // Load Model
        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads(1);
        try {
            session = Ort::Session(env, "sentinel_v1.onnx", opts);
        } catch (...) {
            std::cerr << "CRITICAL ERROR: 'sentinel_v1.onnx' NOT FOUND!\n";
            exit(1);
        }
    }

    // Returns <MSE Error, Culprit Index>
    std::pair<float, int> Predict(const TelemetryPacket& p) {
        float raw[8] = {
            p.engine_rpm, p.vehicle_speed_kmh, (float)p.throttle_pos,
            (float)p.engine_load, (float)p.coolant_temp, p.oil_pressure_kpa,
            p.battery_voltage, (float)p.gear_position
        };

        // Normalize
        std::vector<float> input_vals(8);
        for(int i=0; i<8; i++) {
            input_vals[i] = (raw[i] - min_vals[i]) / (diff_vals[i] + 1e-5);
        }

        auto mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value tensor = Ort::Value::CreateTensor<float>(mem, input_vals.data(), 8, input_dims.data(), 2);

        auto outputs = session.Run(Ort::RunOptions{nullptr}, input_names.data(), &tensor, 1, output_names.data(), 1);
        float* recon = outputs[0].GetTensorMutableData<float>();

        // Calculate MSE and find worst feature
        float total_mse = 0;
        float max_diff = -1.0;
        int worst_idx = 0;

        for(int i=0; i<8; i++) {
            float diff = (input_vals[i] - recon[i]);
            float sq = diff * diff;
            total_mse += sq;
            if (sq > max_diff) { max_diff = sq; worst_idx = i; }
        }

        return { total_mse / 8.0f, worst_idx };
    }
};

// --- 4. ANALYST (Context Engine) ---
class Analyst {
    std::deque<TelemetryPacket> history;
    std::vector<std::string> feature_names = {
        "ENGINE RPM", "VEHICLE SPEED", "THROTTLE", "ENGINE LOAD",
        "COOLANT TEMP", "OIL PRESSURE", "BATTERY VOLTAGE", "GEAR POS"
    };

public:
    void Push(const TelemetryPacket& p) {
        history.push_back(p);
        if (history.size() > HISTORY_SIZE) history.pop_front();
    }

    std::string CalculateTrend(int idx) {
        if (history.size() < 10) return "ANALYZING...";
        // Simple heuristic: compare avg of last 5 vs avg of first 5 in window
        float start_avg = 0, end_avg = 0;
        int window = 5;
        for(int i=0; i<window; i++) {
            if (idx == 5) { // Oil
                start_avg += history[i].oil_pressure_kpa;
                end_avg += history[history.size()-1-i].oil_pressure_kpa;
            }
            // Add other cases if needed
        }
        float diff = end_avg - start_avg;
        if (diff < -50) return "PLUMMETING";
        if (diff < -10) return "DROPPING";
        if (diff > 50) return "SPIKING";
        return "STABLE";
    }

    AnalysisResult Interpret(float error, int culprit_idx, float threshold) {
        AnalysisResult res;
        res.deviation = (error / threshold) * 100.0f;
        
        if (error > threshold) {
            res.is_critical = true;
            res.root_cause = feature_names[culprit_idx];
            res.status = "PHYSICS VIOLATION ";
            res.trend = CalculateTrend(culprit_idx);
        }
        return res;
    }
};

// --- 5. VISUALIZER ---
#define C_RESET  "\033[0m"
#define C_RED    "\033[31m"
#define C_GREEN  "\033[32m"
#define C_YELLOW "\033[33m"
#define C_BLUE   "\033[34m"
#define C_CYAN   "\033[36m"
#define C_BOLD   "\033[1m"
#define C_CLS    "\033[2J\033[1;1H"

std::string draw_bar(float val, float max, int width, std::string color) {
    if (val < 0) val = 0; if (val > max) val = max;
    int fill = (int)((val / max) * width);
    std::string s = "["; s += color;
    for (int i=0; i<width; i++) s += (i < fill ? "|" : ".");
    s += C_RESET + std::string("]");
    return s;
}

void ui_loop() {
    std::cout << C_CLS;
    while(running) {
        AppData local;
        { std::lock_guard<std::mutex> lock(state.mtx); local = state.data; }

        std::cout << "\033[1;1H";
        std::cout << C_BOLD << C_BLUE << "SENTINEL // NEURAL MONITOR // v5.0 (ONNX)" << C_RESET << "\n";
        std::cout << "==================================================\n";

        if (!has_data) {
            std::cout << C_YELLOW << "\n[!] WAITING FOR DATA STREAM...\n" << C_RESET;
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); continue;
        }

        std::cout << C_CYAN << "+-- LIVE TELEMETRY ------------------------------+" << C_RESET << "\n";
        std::cout << " RPM : " << std::setw(4) << (int)local.rpm << " " << draw_bar(local.rpm, 4000, 15, C_GREEN) << " SPD: " << (int)local.speed << "\n";
        std::cout << " LOAD: " << std::setw(4) << local.load << "% " << draw_bar(local.load, 100, 15, C_YELLOW) << " THR: " << local.thr << "%\n";
        std::cout << " OIL : " << std::setw(4) << (int)local.oil << " " << draw_bar(local.oil, 800, 15, (local.oil<100?C_RED:C_GREEN)) << " TMP: " << (int)local.temp << "C\n";
        
        std::cout << C_CYAN << "+-- NEURAL ENGINE -------------------------------+" << C_RESET << "\n";
        std::string status_col = local.analysis.is_critical ? C_RED : C_GREEN;
        std::cout << " STATUS: " << status_col << local.analysis.status << C_RESET << "\n";
        std::cout << " MSE   : " << std::fixed << std::setprecision(4) << local.anomaly_score << "\n";
        std::cout << " CAUSE : " << local.analysis.root_cause << "          \n"; // Padding
        std::cout << " TREND : " << local.analysis.trend << "               \n"; 

        if (local.alert_visible) {
            std::cout << "\n" << C_RED << C_BOLD;
            std::cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << "\n";
            std::cout << "   [CRITICAL] " << local.analysis.root_cause << " ANOMALY\n";
            std::cout << "   MSE ERROR: " << local.anomaly_score << " (High Deviation)\n";
            std::cout << "   ACTION: PRESS [SPACE] TO ACKNOWLEDGE\n";
            std::cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << C_RESET << "\033[K\n";
        } else {
            std::cout << "\n\033[K\n\033[K\n\033[K\n\033[K\n"; 
        }

        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// --- 6. NETWORK WORKER ---
void net_loop() {
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    int opt = 1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in servaddr = {0};
    servaddr.sin_family = AF_INET; servaddr.sin_addr.s_addr = INADDR_ANY; servaddr.sin_port = htons(PORT);
    bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));
    
    uint8_t buffer[BUFFER_SIZE];
    
    // Initialize AI and Analyst
    NeuralEngine ai;
    Analyst analyst;
    
    // Auto-Calibration Variables
    bool calibrated = false;
    float sum_mse = 0;
    int samples = 0;
    float threshold = 0.05f;

    while(running) {
        ssize_t len = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, nullptr, nullptr);
        if (len == sizeof(TelemetryPacket)) {
            TelemetryPacket* p = (TelemetryPacket*)buffer;
            if (p->sync_word == 0xCAFEBABE) {
                has_data = true;
                analyst.Push(*p);

                // RUN ONNX INFERENCE
                auto result = ai.Predict(*p);
                float mse = result.first;
                int culprit = result.second;

                // Auto-Calibrate Threshold on first 100 packets
                if (!calibrated) {
                    sum_mse += mse;
                    samples++;
                    if(samples > 100) {
                        threshold = (sum_mse / samples) * 4.0f; // 4x Mean
                        if (threshold < 0.01) threshold = 0.01;
                        calibrated = true;
                    }
                }

                AnalysisResult res = analyst.Interpret(mse, culprit, threshold);

                {
                    std::lock_guard<std::mutex> lock(state.mtx);
                    state.data.rpm = p->engine_rpm;
                    state.data.speed = p->vehicle_speed_kmh;
                    state.data.thr = p->throttle_pos;
                    state.data.load = p->engine_load;
                    state.data.temp = p->coolant_temp;
                    state.data.oil = p->oil_pressure_kpa;
                    state.data.volt = p->battery_voltage;
                    state.data.gear = p->gear_position;
                    
                    state.data.anomaly_score = mse;
                    state.data.analysis = res;

                    if (res.is_critical && calibrated) {
                        if (!ack_latch) state.data.alert_visible = true;
                    } else {
                        ack_latch = false;
                        state.data.alert_visible = false;
                    }
                }
            }
        }
    }
}

// --- 7. INPUT WORKER ---
void input_loop() {
    struct termios oldt, newt; tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt; newt.c_lflag &= ~(ICANON | ECHO); tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);

    while(running) {
        char c;
        if(read(STDIN_FILENO, &c, 1) > 0) {
            if (c == ' ') { 
                ack_latch = true;
                std::lock_guard<std::mutex> lock(state.mtx);
                state.data.alert_visible = false; 
            }
            if (c == 'q') running = false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

int main() {
    std::thread net(net_loop);
    std::thread ui(ui_loop);
    std::thread inp(input_loop);
    net.join(); ui.join(); inp.join();
    return 0;
}