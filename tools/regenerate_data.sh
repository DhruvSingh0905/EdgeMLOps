#!/bin/bash

# Define paths
DB_PATH="/tmp/sentinel_db"
CSV_PATH="build/training_data.csv"

# 1. Clean old data
echo "[-] Wiping old database and CSV..."
rm -rf $DB_PATH $CSV_PATH

# 2. Start Sentinel in Background
# Since 'sentinel_v1.onnx' might exist from a bad run, we temporarily rename it
# to FORCE the C++ engine into 'Data Collection Mode'
if [ -f "sentinel_v1.onnx" ]; then
    mv sentinel_v1.onnx sentinel_v1.onnx.bak
    mv model_config.json model_config.json.bak
fi

echo "[+] Starting Sentinel (Data Collection Mode)..."
./build/sentinel > /dev/null 2>&1 &
SENTINEL_PID=$!
sleep 2

# 3. Run Simulation (60 Seconds)
echo "[+] Simulating 60s of driving (Idle -> Accel -> Cruise)..."
python3 tools/bus_sim.py --mode peace --rate 100 &
SIM_PID=$!

# Countdown
for i in {60..1}; do
    echo -ne "    Time remaining: $i s \r"
    sleep 1
done
echo ""

# 4. Stop Processes
echo "[+] Stopping processes..."
kill $SENTINEL_PID $SIM_PID
wait 2>/dev/null

# 5. Restore Model Files (if we hid them)
if [ -f "sentinel_v1.onnx.bak" ]; then
    mv sentinel_v1.onnx.bak sentinel_v1.onnx
    mv model_config.json.bak model_config.json
fi

# 6. Export Data
echo "[+] Exporting data to CSV..."
./build/export_csv

# 7. Check result
if [ -f "$CSV_PATH" ]; then
    COUNT=$(wc -l < $CSV_PATH)
    echo -e "\033[1;32m[SUCCESS] Generated $COUNT rows of training data.\033[0m"
else
    echo -e "\033[1;31m[FAIL] CSV generation failed.\033[0m"
fi