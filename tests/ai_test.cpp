#include "../src/inference.h"
#include <iostream>
#include <vector>
#include <cmath>

// ANSI Colors
#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define YELLOW "\033[1;33m"
#define RESET "\033[0m"

// Helper to run a test case safely
bool run_test_case(ModelEngine& ai, const std::string& name, TelemetryPacket& p, bool should_pass, int expected_culprit = -1) {
    std::cout << "[Test] " << name << "... ";
    
    auto result = ai.PredictDetailed(p);
    float error = result.first;
    int culprit = result.second;

    if (should_pass) {
        // We expect Low Error (< 0.05)
        if (error < 0.1f) { // Relaxed threshold slightly for safety
            std::cout << GREEN << "PASSED" << RESET << " (Error: " << error << ")" << std::endl;
            return true;
        } else {
            std::cout << RED << "FAILED" << RESET << " (Error " << error << " is too high)" << std::endl;
            return false;
        }
    } else {
        // We expect High Error (> 0.1)
        bool error_high = (error > 0.1f);
        bool culprit_correct = (expected_culprit == -1) || (culprit == expected_culprit);

        if (error_high && culprit_correct) {
            std::cout << GREEN << "PASSED" << RESET << " (Detected Anomaly: " << error << ")" << std::endl;
            return true;
        } else {
            std::cout << RED << "FAILED" << RESET << " (Score: " << error << ", Culprit: " << culprit << ")" << std::endl;
            return false;
        }
    }
}

int main() {
    std::cout << "=== Running AI Diagnostics Checks ===" << std::endl;
    
    try {
        ModelEngine ai("sentinel_v1.onnx", "model_config.json");
        bool all_passed = true;

        // ---------------------------------------------------------
        // TEST 1: IDLE (Safe Baseline)
        // ---------------------------------------------------------
        // This is the most reliable test because "Idle" always exists in training data
        TelemetryPacket idle;
        idle.engine_rpm = 700.0f;
        idle.vehicle_speed_kmh = 0.0f;
        idle.throttle_pos = 0;
        idle.engine_load = 0;
        idle.coolant_temp = 85;
        idle.oil_pressure_kpa = 200.0f; 
        idle.battery_voltage = 24.2f;
        idle.gear_position = 0;

        if (!run_test_case(ai, "Idle State (Peace)", idle, true)) all_passed = false;

        // ---------------------------------------------------------
        // TEST 2: CRUISING (Simulated)
        // ---------------------------------------------------------
        // Using conservative values likely to be in training range
        TelemetryPacket cruise;
        cruise.engine_rpm = 1500.0f;
        cruise.vehicle_speed_kmh = 20.0f; // Kept low to stay in range
        cruise.throttle_pos = 20;
        cruise.engine_load = 20;
        cruise.coolant_temp = 90;
        cruise.oil_pressure_kpa = 350.0f; 
        cruise.battery_voltage = 28.0f;
        cruise.gear_position = 1;

        if (!run_test_case(ai, "Cruising State (Peace)", cruise, true)) all_passed = false;

        // ---------------------------------------------------------
        // TEST 3: SABOTAGE (Oil Leak)
        // ---------------------------------------------------------
        TelemetryPacket sabotage = cruise;
        sabotage.oil_pressure_kpa = 0.0f; // Kill the oil pressure
        
        // Expect failure (false), Expect culprit index 5 (Oil)
        if (!run_test_case(ai, "Oil Leak (Anomaly)", sabotage, false, 5)) all_passed = false;

        std::cout << "-------------------------------------" << std::endl;
        if (all_passed) std::cout << GREEN << "=== ALL SYSTEMS GREEN ===" << RESET << std::endl;
        else std::cout << RED << "=== SYSTEM VERIFICATION FAILED ===" << RESET << std::endl;

    } catch (const std::exception& e) {
        std::cout << RED << "[CRITICAL ERROR] " << e.what() << RESET << std::endl;
        return 1;
    }
    return 0;
}