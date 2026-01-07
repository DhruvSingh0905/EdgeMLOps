#pragma once

#include <rocksdb/db.h>
#include <string>
#include <optional>
#include <vector>
#include <filesystem>

class StorageEngine {
public:
    // Opens (or creates) the DB at the specified path
    explicit StorageEngine(const std::string& db_path);
    ~StorageEngine();

    // Standard KV operations
    void Put(const std::string& key, const std::string& value);
    std::optional<std::string> Get(const std::string& key) const;
    void Delete(const std::string& key);

    // Scan range [start, end)
    std::vector<std::pair<std::string, std::string>> Scan(const std::string& start, const std::string& end) const;

private:
    std::unique_ptr<rocksdb::DB> db_;
    std::string db_path_;
};