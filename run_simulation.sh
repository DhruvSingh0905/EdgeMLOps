#!/bin/bash

# --- Configuration ---
BUILD_DIR="build"
DB_PATH="/tmp/sentinel_db"

# --- Colors ---
GREEN='\033[0;32m'
CYAN='\033[0;36m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# --- 1. Cleanup Function (Runs on Exit/Ctrl+C) ---
function on_exit {
    echo -e "${NC}" # Reset color
    
    # A. Kill the Sentinel if it's running
    if [ ! -z "$SENTINEL_PID" ]; then
        echo -e "${GREEN}[+] Stopping Sentinel Engine (PID $SENTINEL_PID)...${NC}"
        kill $SENTINEL_PID 2>/dev/null
        wait $SENTINEL_PID 2>/dev/null
    fi

    # B. PROOF OF PERSISTENCE (Verify data exists before deleting it)
    echo -e "\n${YELLOW}[?] Verifying Persistence (Reading back from RocksDB)...${NC}"
    if [ -f "./build/inspect_db" ]; then
        ./build/inspect_db
    else
        echo -e "${RED}[!] 'inspect_db' tool not found.${NC}"
    fi

    # C. FINAL CLEANUP (Wipe the DB from disk)
    echo -e "${YELLOW}[?] Clearing Database Storage ($DB_PATH)...${NC}"
    rm -rf $DB_PATH
    echo -e "${GREEN}[+] System Cleaned. Done.${NC}"
}

# Register the trap: Run 'on_exit' when the script ends or receives Ctrl+C
trap on_exit EXIT

# --- 2. Build System ---
if [[ "$OSTYPE" == "darwin"* ]]; then
    CORES=$(sysctl -n hw.ncpu)
else
    CORES=$(nproc 2>/dev/null || echo 4)
fi

echo -e "${CYAN}"
echo "========================================================"
echo "   S E N T I N E L   |   MLOps Telemetry Pipeline       "
echo "========================================================"
echo -e "${NC}"

# Cleanup old DB to ensure this is a fresh run
rm -rf $DB_PATH
pkill -f "sentinel" 2>/dev/null
pkill -f "bus_sim.py" 2>/dev/null

echo -e "${GREEN}[+] Building C++ Engine (using $CORES cores)...${NC}"
mkdir -p $BUILD_DIR
cd $BUILD_DIR
cmake .. > /dev/null 2>&1
if make sentinel inspect_db -j$CORES > /dev/null; then
    echo -e "    -> Build Successful."
else
    echo -e "${RED}[!] Build Failed. Check CMake output.${NC}"
    exit 1
fi
cd ..

# --- 3. Run Simulation ---
echo -e "${GREEN}[+] Starting Sentinel Engine (RocksDB Backend)...${NC}"
./build/sentinel &
SENTINEL_PID=$!
sleep 1 

echo -e "${GREEN}[+] Launching Aircraft Simulation (Peace Mode)...${NC}"
echo -e "${CYAN}    -> Sending high-frequency telemetry over UDP 50051${NC}"
echo -e "${CYAN}    -> Press Ctrl+C to stop the simulation.${NC}"
echo ""

# Run Python in foreground. 
# 2000 Hz = High Load to test Ring Buffer
python3 tools/bus_sim.py --mode peace --rate 2000