# Sentinel // Edge AI Anomaly Detector
**A high-performance C++20/Python system for real-time vehicle telemetry monitoring and physics-based anomaly detection.**



## GOAL
Sentinel solves the "Data Deluge" problem on edge devices. Instead of logging thousands of sensor readings blindly, it uses a **Neural Autoencoder** to learn the "Normal Physics" of a vehicle and only triggers high-frequency recording when it detects a statistical anomaly (Physics Violation).

## Tech Stack
* **Systems:** C++20, Lock-Free Ring Buffers (SPSC), Multi-threading (std::thread).
* **AI/ML:** ONNX Runtime (C++), PyTorch (Python), Autoencoders.
* **Networking:** UDP Socket Programming (Raw Binary Protocol).
* **DevOps:** Shell Scripting, Homebrew, Git.

## Quick Start
### 1. Prerequisites (MacOS)

brew install onnxruntime nlohmann-json
pip3 install torch onnx pandas

## 2. Train On-Edge Model
Simulate Capturing data and training the model
./setup_brain.sh

## 3. Running Simulation
./run_demo.sh