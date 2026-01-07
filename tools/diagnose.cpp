#include <iostream>
#include <vector>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

// --- THE STRUCT UNDER TEST ---
// Must match Python: "<IQffBBBffb3xI"
struct __attribute__((packed)) TelemetryPacket {
    uint32_t sync_word;      // 0-3   (4 bytes)
    uint64_t timestamp_ns;   // 4-11  (8 bytes)
    float engine_rpm;        // 12-15 (4 bytes)
    float vehicle_speed_kmh; // 16-19 (4 bytes)
    uint8_t throttle_pos;    // 20    (1 byte)
    uint8_t engine_load;     // 21    (1 byte)
    uint8_t coolant_temp;    // 22    (1 byte)
    float oil_pressure_kpa;  // 23-26 (4 bytes)
    float battery_voltage;   // 27-30 (4 bytes)
    int8_t gear_position;    // 31    (1 byte)
    uint8_t padding[3];      // 32-34 (3 bytes)
    uint32_t checksum;       // 35-38 (4 bytes)
}; // Total: 39 Bytes

void print_hex(const uint8_t* buffer, int len) {
    std::cout << "RAW BYTES: ";
    for(int i=0; i<len; i++) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)buffer[i] << " ";
    }
    std::cout << std::dec << std::endl;
}

int main() {
    std::cout << "=== SENTINEL DIAGNOSTIC TOOL ===" << std::endl;
    std::cout << "Struct Size: " << sizeof(TelemetryPacket) << " bytes (Expected: 39)" << std::endl;

    if (sizeof(TelemetryPacket) != 39) {
        std::cout << "FAIL: Struct size is wrong. Check alignment/packing." << std::endl;
        return 1;
    }
    std::cout << "PASS: Struct size is correct." << std::endl;

    // --- TEST 1: INTERNAL SIMULATION ---
    std::cout << "\n[TEST 1] Internal Serialization Check..." << std::endl;
    
    // Manually build a "Perfect Packet" byte array
    // Sync(CAFEBABE) + Time(0) + RPM(1000.0) ...
    uint8_t test_buffer[39];
    memset(test_buffer, 0, 39);
    
    uint32_t sync = 0xCAFEBABE;
    float rpm = 1000.0f;
    uint8_t throttle = 50;
    
    memcpy(test_buffer, &sync, 4);          // Bytes 0-3
    memcpy(test_buffer + 12, &rpm, 4);      // Bytes 12-15
    memcpy(test_buffer + 20, &throttle, 1); // Byte 20

    // Decode it
    TelemetryPacket* t = reinterpret_cast<TelemetryPacket*>(test_buffer);
    
    if (t->sync_word == 0xCAFEBABE && t->engine_rpm == 1000.0f && t->throttle_pos == 50) {
        std::cout << "PASS: C++ can read its own bytes correctly." << std::endl;
    } else {
        std::cout << "FAIL: Internal decoding failed." << std::endl;
        std::cout << "Read Sync: " << std::hex << t->sync_word << std::dec << std::endl;
        std::cout << "Read RPM: " << t->engine_rpm << std::endl;
        return 1;
    }

    // --- TEST 2: LIVE NETWORK CHECK ---
    std::cout << "\n[TEST 2] Listening for Python Sim on UDP 50051..." << std::endl;
    
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("Socket creation failed"); return 1; }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(50051);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed (Is Sentinel or another tool already running?)");
        return 1;
    }

    std::cout << "Waiting for packet... (Run the python script now)" << std::endl;

    uint8_t buffer[1024];
    ssize_t len = recvfrom(sockfd, buffer, 1024, 0, nullptr, nullptr);

    if (len > 0) {
        std::cout << "Received Packet! Length: " << len << " bytes" << std::endl;
        print_hex(buffer, len);

        if (len != 39) {
            std::cout << "FAIL: Length mismatch. Python sent " << len << ", C++ expects 39." << std::endl;
            return 1;
        }

        TelemetryPacket* p = reinterpret_cast<TelemetryPacket*>(buffer);
        std::cout << "Decoded Sync: 0x" << std::hex << p->sync_word << std::dec << std::endl;
        
        if (p->sync_word == 0xCAFEBABE) {
            std::cout << "PASS: Sync Word Matches." << std::endl;
            std::cout << "--- LIVE VALUES ---" << std::endl;
            std::cout << "RPM: " << p->engine_rpm << std::endl;
            std::cout << "SPD: " << p->vehicle_speed_kmh << std::endl;
            std::cout << "THR: " << (int)p->throttle_pos << std::endl;
            std::cout << "VOL: " << p->battery_voltage << std::endl;
        } else {
            std::cout << "FAIL: Sync Word is wrong. Alignment is off." << std::endl;
        }

    } else {
        std::cout << "Error receiving data." << std::endl;
    }

    close(sockfd);
    return 0;
}