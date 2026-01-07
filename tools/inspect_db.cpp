#include "../src/storage.h"
#include <iostream>

int main() {
    // Open the SAME path used by sentinel
    StorageEngine db("/tmp/sentinel_db"); 
    
    std::cout << "--- Dumping Last 10 Records ---" << std::endl;
    
    // Scan everything (in real life you'd limit this)
    auto results = db.Scan("", ""); 
    
    int count = 0;
    // Show the last 10 entries
    for (auto it = results.rbegin(); it != results.rend(); ++it) {
        std::cout << it->first << " => " << it->second << std::endl;
        if (++count >= 10) break;
    }
    
    std::cout << "Total Records: " << results.size() << std::endl;
    return 0;
}