#pragma once
#include "protocol.h"
#include <vector>
#include <string>
#include <deque>
#include <numeric>
#include <cmath>
#include <sstream>
#include <iomanip>

// Human-readable names
static const std::vector<std::string> FEATURE_NAMES = {
    "Engine RPM", "Vehicle Speed", "Throttle Pos", "Engine Load", 
    "Coolant Temp", "Oil Pressure", "Battery Voltage", "Gear Position"
};

struct IncidentReport {
    std::string root_cause;
    std::string trend_desc;
    float severity_score;
    float deviation_percent;
    std::string recommendation;
    
    // Snapshot of context when alert happened
    float snap_rpm;
    float snap_temp;
    float snap_val; // The value of the failing sensor
};

class Diagnostics {
public:
    static IncidentReport Analyze(const std::deque<TelemetryPacket>& buffer, int feature_idx, float error, float threshold, const TelemetryPacket& current) {
        IncidentReport report;
        report.root_cause = FEATURE_NAMES[feature_idx];
        report.severity_score = error;
        report.snap_rpm = current.engine_rpm;
        report.snap_temp = (float)current.coolant_temp;

        // 1. Calculate Trend Slope
        if (buffer.size() < 10) {
            report.trend_desc = "Insufficient Data";
        } else {
            std::vector<float> y_values;
            auto start_it = buffer.end() - 10;
            for (auto it = start_it; it != buffer.end(); ++it) {
                switch (feature_idx) {
                    case 0: y_values.push_back(it->engine_rpm); break;
                    case 1: y_values.push_back(it->vehicle_speed_kmh); break;
                    case 3: y_values.push_back(it->engine_load); break;
                    case 4: y_values.push_back(it->coolant_temp); break;
                    case 5: y_values.push_back(it->oil_pressure_kpa); break;
                    case 6: y_values.push_back(it->battery_voltage); break;
                    default: y_values.push_back(0); 
                }
            }
            
            // Linear Regression Slope
            float n = y_values.size();
            float sum_x = 0, sum_y = 0, sum_xy = 0, sum_xx = 0;
            for (int i = 0; i < n; ++i) {
                sum_x += i;
                sum_y += y_values[i];
                sum_xy += i * y_values[i];
                sum_xx += i * i;
            }
            float slope = (n * sum_xy - sum_x * sum_y) / (n * sum_xx - sum_x * sum_x);
            
            // Determine Trend Description
            if (slope > 15.0f) report.trend_desc = "SPIKING CRITICALLY";
            else if (slope > 2.0f) report.trend_desc = "Rising Rapidly";
            else if (slope < -15.0f) report.trend_desc = "PLUMMETING";
            else if (slope < -2.0f) report.trend_desc = "Dropping Rapidly";
            else report.trend_desc = "Abnormal Drift";

            // Snapshot the failing value
            if (!y_values.empty()) report.snap_val = y_values.back();
        }

        // 2. Calculate Deviation % (Heuristic)
        // We assume the model's "error" correlates to how far off we are from normal
        // This is a rough visualization metric
        report.deviation_percent = (error / threshold) * 100.0f;

        // 3. Generate Recommendation
        if (feature_idx == 5) report.recommendation = "STOP ENGINE IMMEDIATELY"; // Oil
        else if (feature_idx == 4) report.recommendation = "CHECK COOLANT LEVEL"; // Temp
        else if (feature_idx == 6) report.recommendation = "INSPECT ALTERNATOR"; // Volt
        else report.recommendation = "RTB FOR DIAGNOSTICS";

        return report;
    }
};