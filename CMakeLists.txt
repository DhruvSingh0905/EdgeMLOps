cmake_minimum_required(VERSION 3.20)
project(SentinelProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Dependencies ---
if(EXISTS "/opt/homebrew/include")
    include_directories("/opt/homebrew/include")
    link_directories("/opt/homebrew/lib")
elseif(EXISTS "/usr/local/include")
    include_directories("/usr/local/include")
    link_directories("/usr/local/lib")
endif()

# Find ONNX Runtime
include_directories(/opt/homebrew/include/onnxruntime)

# --- Libraries ---
add_library(storage_lib STATIC src/storage.cpp)
target_link_libraries(storage_lib PRIVATE rocksdb zstd snappy lz4)

# --- Executables ---
# 1. Sentinel
add_executable(sentinel src/main.cpp src/inference.cpp)
# FIX: Removed 'nlohmann_json' from this line
target_link_libraries(sentinel PRIVATE storage_lib rocksdb onnxruntime)

# 2. Tools
add_executable(export_csv tools/export_csv.cpp)
target_link_libraries(export_csv PRIVATE storage_lib rocksdb)

add_executable(inspect_db tools/inspect_db.cpp)
target_link_libraries(inspect_db PRIVATE storage_lib rocksdb)
add_executable(ai_test tests/ai_test.cpp src/inference.cpp)
target_link_libraries(ai_test PRIVATE onnxruntime)