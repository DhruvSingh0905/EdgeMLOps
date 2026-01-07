#!/bin/bash

echo "-------------------------------------"
echo "   PHASE 2: DEPLOYING SENTINEL"
echo "-------------------------------------"

# 1. Check for Brain
if [ ! -f "sentinel_v1.onnx" ]; then
    echo "[!] Error: 'sentinel_v1.onnx' not found."
    echo "    Run './setup_brain.sh' first!"
    exit 1
fi

# 2. Get Homebrew Prefix
BREW_PREFIX=$(brew --prefix)

echo "[*] Found Homebrew at: $BREW_PREFIX"

# 3. Compile Monolith (With Deep Include Paths)
echo "[+] Compiling C++ Engine..."

# We add multiple -I flags to catch wherever the file might be hiding
g++ src/main.cpp -o sentinel_monolith \
    -std=c++17 \
    -pthread \
    -I$BREW_PREFIX/include \
    -I$BREW_PREFIX/include/onnxruntime \
    -I$BREW_PREFIX/include/onnxruntime/core/session \
    -I$BREW_PREFIX/include/onnxruntime/core/providers/cpu \
    -I$BREW_PREFIX/include/nlohmann \
    -L$BREW_PREFIX/lib \
    -lonnxruntime

if [ $? -ne 0 ]; then
    echo "[!] Compile Failed."
    echo "    Debug: Check if '$BREW_PREFIX/include/onnxruntime' exists."
    exit 1
fi

# 4. Start Simulation (CHAOS MODE)
echo "[+] Starting Simulation (Chaos Mode)..."
# Cleanup any old instances first
pkill -f bus_sim.py
python3 tools/bus_sim.py --mode chaos --rate 100 > /dev/null 2>&1 &
SIM_PID=$!

# Ensure python dies when C++ exits
trap "kill $SIM_PID 2>/dev/null" EXIT

# 5. Run Sentinel
echo "[+] Launching Dashboard..."
sleep 1 
./sentinel_monolith