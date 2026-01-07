#include "../src/protocol.h"
#include "../src/storage.h"
#include "../src/processing.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <filesystem>
#include <vector>

// -------------------------------------------------------------------
// HELPER: Clean DB before test
// -------------------------------------------------------------------
void cleanup(const std::string& path) {
    if (std::filesystem::exists(path)) {
        std::filesystem::remove_all(path);
    }
}

// -------------------------------------------------------------------
// TEST 1: Binary Schema Validation (J1939)
// -------------------------------------------------------------------
void test_binary_schema() {
    std::cout << "[Test] Binary Schema (J1939)... ";
    
    // Calculate expected size:
    // Sync(4) + TS(8) + RPM(4) + Spd(4) + Thr(1) + Load(1) + 
    // Temp(1) + Oil(4) + Volt(4) + Gear(1) + Pad(3) + CRC(4) = 39 bytes
    assert(sizeof(TelemetryPacket) == 39);

    TelemetryPacket p;
    // Verify offsets (Packing check)
    size_t offset_ts = (uint8_t*)&p.timestamp_ns - (uint8_t*)&p;
    assert(offset_ts == 4); // Immediately after Sync

    std::cout << "PASSED (Struct is 39 bytes, Packed correctly)" << std::endl;
}

// -------------------------------------------------------------------
// TEST 2: End-to-End Packet Processing
// -------------------------------------------------------------------
void test_packet_processing() {
    std::cout << "[Test] Packet Processing (Struct -> CSV -> DB)... ";
    std::string db_path = "/tmp/test_phase4_pipeline";
    cleanup(db_path);

    // 1. Simulate a Packet Arrival (Raw Memory)
    uint8_t raw_buffer[1024];
    memset(raw_buffer, 0, 1024);

    TelemetryPacket* packet = reinterpret_cast<TelemetryPacket*>(raw_buffer);
    packet->sync_word = 0xCAFEBABE;
    packet->timestamp_ns = 123456789; 
    
    // Simulate J1939 Data
    packet->engine_rpm = 2500.5f;
    packet->vehicle_speed_kmh = 45.0f;
    packet->oil_pressure_kpa = 300.0f;
    packet->coolant_temp = 85;
    packet->battery_voltage = 24.5f;

    // 2. Process it
    {
        StorageEngine db(db_path);
        
        // Pass the struct directly (New Logic)
        process_payload(db, *packet);

        // 3. Verify Parsing & Storage
        // processing.h stores it as a CSV string keyed by timestamp
        auto val = db.Get("123456789");

        assert(val.has_value());
        // Check if string contains our values
        // Expected format includes "2500.50,45.00,..."
        std::string stored = *val;
        assert(stored.find("2500.50") != std::string::npos); // RPM
        assert(stored.find("300.00") != std::string::npos);  // Oil
    }

    std::cout << "PASSED" << std::endl;
}

int main() {
    std::cout << "=== Running J1939 Integrity Tests ===" << std::endl;
    
    test_binary_schema();
    test_packet_processing();

    std::cout << "=== ALL TESTS PASSED ===" << std::endl;
    return 0;
}