#pragma once
#include "scanner.h"
#include <filesystem>
#include <string>

std::string make_json_report(const ScanResult& result);
bool write_report_atomic(const std::filesystem::path& destination,
                         const ScanResult& result, std::string& error);
std::string make_human_report(const ScanResult& result,
                              const std::filesystem::path& scanned_directory);
