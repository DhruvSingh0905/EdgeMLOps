#pragma once
#include <cstdint>

// This MUST match the Python struct.pack format: "<IQffBBBffb3xI"
// Total Size: 39 Bytes

#define PACKED_STRUCT struct __attribute__((packed))

PACKED_STRUCT TelemetryPacket {
    uint32_t sync_word;      // 4 bytes
    uint64_t timestamp_ns;   // 8 bytes
    float engine_rpm;        // 4 bytes
    float vehicle_speed_kmh; // 4 bytes
    uint8_t throttle_pos;    // 1 byte
    uint8_t engine_load;     // 1 byte
    uint8_t coolant_temp;    // 1 byte
    float oil_pressure_kpa;  // 4 bytes
    float battery_voltage;   // 4 bytes
    int8_t gear_position;    // 1 byte
    uint8_t padding[3];      // 3 bytes (Padding)
    uint32_t checksum;       // 4 bytes
};