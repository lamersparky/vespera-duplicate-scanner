#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct ScannedFile {
    std::filesystem::path path;
    std::string absolute_path;
    std::string sha1;
    std::uintmax_t size_bytes{};
};

struct DuplicateGroup {
    std::size_t group_id{};
    std::string sha1;
    std::uintmax_t size_bytes{};
    std::vector<std::string> files;
};

struct ScanStats {
    std::uintmax_t files_discovered{};
    std::uintmax_t files_hashed{};
    std::uintmax_t bytes_hashed{};
    std::uintmax_t unreadable_files{};
    std::uintmax_t changed_files{};
    std::uintmax_t duplicate_groups{};
    std::uintmax_t duplicate_files{};
    std::uintmax_t potential_savings{};
};

struct ScanResult {
    std::vector<DuplicateGroup> groups;
    ScanStats stats;
    bool complete{false};
};

ScanResult run_scan(const std::filesystem::path& start_dir);
