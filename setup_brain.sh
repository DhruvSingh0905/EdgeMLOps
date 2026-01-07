#!/bin/bash

# --- Configuration ---
BUILD_DIR="build"
mkdir -p $BUILD_DIR

echo "-------------------------------------"
echo "   PHASE 1: DATA CAPTURE & TRAINING"
echo "-------------------------------------"

# 1. Create the Capture Tool (if missing)
cat <<EOF > tools/capture_training_data.py
import socket
import struct
import csv
import time

# Same Protocol Definition (39 Bytes)
PACKET_FMT = "<IQffBBBffb3xI"
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", 50051))

print("[*] Listening for training data... (60 seconds)")
with open("build/training_data.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["timestamp","rpm","speed","throttle","load","temp","oil","volt","gear"])
    
    start = time.time()
    count = 0
    while time.time() - start < 60:
        data, _ = sock.recvfrom(1024)
        if len(data) == 39:
            vals = struct.unpack(PACKET_FMT, data)
            # Skip Sync [0] and Checksum [-1]
            writer.writerow([vals[1], vals[2], vals[3], vals[4], vals[5], vals[6], vals[7], vals[8], vals[9]])
            count += 1
            if count % 1000 == 0: print(f"    Captured {count} samples...")

print(f"[+] Done. Saved {count} samples.")
EOF

# 2. Start Simulation (PEACE MODE)
echo "[+] Starting Simulation (Peace Mode)..."
python3 tools/bus_sim.py --mode peace --rate 200 > /dev/null 2>&1 &
SIM_PID=$!
# Ensure sim dies if script aborts
trap "kill $SIM_PID 2>/dev/null" EXIT

# 3. Capture Data
echo "[+] Capturing fleet data..."
python3 tools/capture_training_data.py

# 4. Stop Sim
kill $SIM_PID
trap - EXIT # Clear trap
echo "[+] Data capture complete."
echo ""

# 5. Train Model
echo "[+] Training Neural Network..."
python3 tools/train.py

echo ""
echo "-------------------------------------"
echo "   BRAIN READY: sentinel_v1.onnx"
echo "-------------------------------------"