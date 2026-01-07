#include "inference.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include <cmath>
#include <algorithm> // For std::max_element

using json = nlohmann::json;

ModelEngine::ModelEngine(const std::string& model_path, const std::string& config_path) 
    : env_(ORT_LOGGING_LEVEL_WARNING, "SentinelAI") {
    
    std::ifstream f(config_path);
    json data = json::parse(f);
    for (auto& x : data["min"]) min_vals_.push_back(x);
    for (auto& x : data["diff"]) diff_vals_.push_back(x);

    Ort::SessionOptions opts;
    opts.SetIntraOpNumThreads(1);
    session_ = Ort::Session(env_, model_path.c_str(), opts);
}

std::pair<float, int> ModelEngine::PredictDetailed(const TelemetryPacket& packet) {
    float raw[8] = {
        packet.engine_rpm, packet.vehicle_speed_kmh, (float)packet.throttle_pos,
        (float)packet.engine_load, (float)packet.coolant_temp, packet.oil_pressure_kpa,
        packet.battery_voltage, (float)packet.gear_position
    };

    std::vector<float> input_vals(8);
    for (int i = 0; i < 8; i++) {
        input_vals[i] = (raw[i] - min_vals_[i]) / diff_vals_[i];
    }

    auto mem_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        mem_info, input_vals.data(), 8, input_dims_.data(), 2);

    auto outputs = session_.Run(Ort::RunOptions{nullptr}, input_names_.data(), &input_tensor, 1, output_names_.data(), 1);

    float* out_data = outputs[0].GetTensorMutableData<float>();
    
    float total_mse = 0.0f;
    float max_diff = -1.0f;
    int worst_feature_idx = 0;

    // Calculate error per feature to find the culprit
    for (int i = 0; i < 8; i++) {
        float diff = (input_vals[i] - out_data[i]);
        float sq_diff = diff * diff;
        total_mse += sq_diff;
        
        if (sq_diff > max_diff) {
            max_diff = sq_diff;
            worst_feature_idx = i;
        }
    }
    
    return { total_mse / 8.0f, worst_feature_idx };
}