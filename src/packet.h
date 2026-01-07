// src/packet.h
#pragma once
#include <cstdint>

// Fixed payload size simplifies memory management on the embedded side
#define PACKET_PAYLOAD_SIZE 64
#define SYNC_WORD_CONST 0xCAFEBABE

/**
 * The "Wire Format" for our telemetry.
 * Total Size: 4 + 8 + 2 + 2 + 64 + 4 = 84 Bytes
 */
struct __attribute__((packed)) TelemetryPacket {
    uint32_t sync;           // 0xCAFEBABE (Start Frame Delimiter)
    uint64_t timestamp_ns;   // Nanoseconds since epoch
    uint16_t message_id;     // ID of the sensor (e.g., 0x10=Engine, 0x20=GPS)
    uint16_t payload_len;    // Actual useful bytes in the payload
    uint8_t  payload[PACKET_PAYLOAD_SIZE]; // Fixed buffer
    uint32_t crc32;          // Integrity check
};