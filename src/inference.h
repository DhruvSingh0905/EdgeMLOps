#pragma once
#include "protocol.h"
#include <vector>
#include <string>
#include <onnxruntime_cxx_api.h>

class ModelEngine {
public:
    ModelEngine(const std::string& model_path, const std::string& config_path);
    
    // Returns PAIR: <Total MSE, Index of Worst Feature>
    std::pair<float, int> PredictDetailed(const TelemetryPacket& packet);

private:
    Ort::Env env_;
    Ort::Session session_{nullptr};
    std::vector<float> min_vals_;
    std::vector<float> diff_vals_;
    
    std::vector<const char*> input_names_ = {"input"};
    std::vector<const char*> output_names_ = {"output"};
    std::vector<int64_t> input_dims_ = {1, 8};
};