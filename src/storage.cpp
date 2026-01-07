#include "storage.h"
#include <iostream>
#include <rocksdb/options.h>

StorageEngine::StorageEngine(const std::string& path) : db_path_(path) {
    rocksdb::Options options;
    options.create_if_missing = true;
    
    // Optimizations for write-heavy workloads (Telemetry)
    options.write_buffer_size = 64 * 1024 * 1024; // 64MB Memtable
    options.max_write_buffer_number = 3;
    options.target_file_size_base = 64 * 1024 * 1024;

    rocksdb::DB* raw_db;
    rocksdb::Status status = rocksdb::DB::Open(options, path, &raw_db);

    if (!status.ok()) {
        std::cerr << "[Fatal] Unable to open RocksDB: " << status.ToString() << std::endl;
        exit(1);
    }
    db_.reset(raw_db);
}

StorageEngine::~StorageEngine() {
    // raw_db is automatically deleted by unique_ptr
}

void StorageEngine::Put(const std::string& key, const std::string& value) {
    rocksdb::Status s = db_->Put(rocksdb::WriteOptions(), key, value);
    if (!s.ok()) {
        std::cerr << "[Error] Put failed: " << s.ToString() << std::endl;
    }
}

std::optional<std::string> StorageEngine::Get(const std::string& key) const {
    std::string value;
    rocksdb::Status s = db_->Get(rocksdb::ReadOptions(), key, &value);
    if (s.IsNotFound()) return std::nullopt;
    if (!s.ok()) {
        std::cerr << "[Error] Get failed: " << s.ToString() << std::endl;
        return std::nullopt;
    }
    return value;
}

void StorageEngine::Delete(const std::string& key) {
    db_->Delete(rocksdb::WriteOptions(), key);
}

std::vector<std::pair<std::string, std::string>> StorageEngine::Scan(const std::string& start, const std::string& end) const {
    std::vector<std::pair<std::string, std::string>> result;
    
    // Iterator cleanup is handled by unique_ptr if we used one, but raw pointer is standard for RocksDB iters
    rocksdb::Iterator* it = db_->NewIterator(rocksdb::ReadOptions());
    
    if (start.empty()) {
        it->SeekToFirst();
    } else {
        it->Seek(start);
    }

    for (; it->Valid(); it->Next()) {
        std::string key = it->key().ToString();
        // Stop if we hit the end key
        if (!end.empty() && key >= end) break;
        
        result.emplace_back(key, it->value().ToString());
    }

    if (!it->status().ok()) {
        std::cerr << "[Error] Scan iterator error: " << it->status().ToString() << std::endl;
    }

    delete it;
    return result;
}