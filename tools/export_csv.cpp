#include "../src/storage.h"
#include <iostream>
#include <fstream>

int main() {
    // 1. Open Database
    StorageEngine db("/tmp/sentinel_db");
    
    // 2. Create Output File
    std::ofstream csv_file("training_data.csv");
    if (!csv_file.is_open()) {
        std::cerr << "Failed to open training_data.csv" << std::endl;
        return 1;
    }

    // 3. Write Header (Must match Python training script)
    csv_file << "rpm,speed,throttle,load,temp,oil,volt,gear\n";

    std::cout << "[Exporter] Scanning RocksDB..." << std::endl;
    auto results = db.Scan("", "");

    // 4. Dump Data
    for (const auto& [ts, val_str] : results) {
        csv_file << val_str << "\n";
    }

    std::cout << "[Exporter] Successfully exported " << results.size() << " samples." << std::endl;
    return 0;
}