#pragma once
#include "storage.h"
#include "protocol.h"
#include <string>
#include <sstream>
#include <iomanip>

// Formats the binary packet into a CSV string for storage
// "RPM,SPEED,THROTTLE,LOAD,TEMP,OIL,VOLT,GEAR"
inline void process_payload(StorageEngine& db, const TelemetryPacket& packet) {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) 
       << packet.engine_rpm << "," 
       << packet.vehicle_speed_kmh << ","
       << (int)packet.throttle_pos << ","
       << (int)packet.engine_load << ","
       << (int)packet.coolant_temp << ","
       << packet.oil_pressure_kpa << ","
       << packet.battery_voltage << ","
       << (int)packet.gear_position;

    // Key: Timestamp, Value: CSV String
    db.Put(std::to_string(packet.timestamp_ns), ss.str());
}