#include "report.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <unistd.h>

namespace {
std::string json_escape(const std::string& value) {
    std::ostringstream out;
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<unsigned int>(c) << std::dec;
                } else out << static_cast<char>(c);
        }
    }
    return out.str();
}
std::string format_bytes(std::uintmax_t n) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double v = static_cast<double>(n);
    int u = 0;
    while (v >= 1024.0 && u < 4) { v /= 1024.0; ++u; }
    std::ostringstream out;
    out << std::fixed << std::setprecision(u == 0 ? 0 : 2) << v << ' ' << units[u];
    return out.str();
}
}

std::string make_json_report(const ScanResult& result) {
    std::ostringstream out;
    out << "{\n"
        << "  \"format\": \"vespera-duplicate-report\",\n"
        << "  \"version\": 1,\n"
        << "  \"algorithm\": \"SHA1\",\n"
        << "  \"scan_complete\": " << (result.complete ? "true" : "false") << ",\n"
        << "  \"duplicate_groups\": [";
    for (std::size_t i = 0; i < result.groups.size(); ++i) {
        const auto& g = result.groups[i];
        out << (i == 0 ? "\n" : ",\n")
            << "    {\n"
            << "      \"group_id\": " << g.group_id << ",\n"
            << "      \"sha1\": \"" << json_escape(g.sha1) << "\",\n"
            << "      \"size_bytes\": " << g.size_bytes << ",\n"
            << "      \"files\": [";
        for (std::size_t j = 0; j < g.files.size(); ++j)
            out << (j == 0 ? "\n" : ",\n") << "        \"" << json_escape(g.files[j]) << "\"";
        if (!g.files.empty()) out << '\n' << "      ";
        out << "]\n    }";
    }
    if (!result.groups.empty()) out << '\n' << "  ";
    out << "]\n}\n";
    return out.str();
}

bool write_report_atomic(const std::filesystem::path& destination,
                         const ScanResult& result, std::string& error) {
    const auto temp = destination.string() + ".tmp." + std::to_string(::getpid());
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) { error = "cannot open temporary report: " + temp; return false; }
        const std::string data = make_json_report(result);
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.flush();
        if (!out) {
            error = "failed while writing temporary report";
            out.close();
            std::remove(temp.c_str());
            return false;
        }
    }
    if (std::rename(temp.c_str(), destination.c_str()) != 0) {
        error = "cannot replace report: " + std::string(std::strerror(errno));
        std::remove(temp.c_str());
        return false;
    }
    return true;
}

std::string make_human_report(const ScanResult& result,
                              const std::filesystem::path& scanned_directory) {
    std::ostringstream out;
    out << "VESPERA DUPLICATE SCANNER 1.0.0\n"
        << "Scanned directory: " << scanned_directory.string() << "\n"
        << "Files discovered : " << result.stats.files_discovered << "\n"
        << "Files hashed     : " << result.stats.files_hashed << "\n"
        << "Unreadable       : " << result.stats.unreadable_files << "\n"
        << "Changed during scan: " << result.stats.changed_files << "\n"
        << "Duplicate groups : " << result.stats.duplicate_groups << "\n"
        << "Duplicate files  : " << result.stats.duplicate_files << "\n"
        << "Potential savings: " << format_bytes(result.stats.potential_savings) << "\n"
        << "\n";
    if (result.groups.empty()) {
        out << "No confirmed duplicate files were found.\n";
        return out.str();
    }
    for (const auto& group : result.groups) {
        out << "============================================================\n"
            << "GROUP " << group.group_id << " | " << format_bytes(group.size_bytes)
            << " each | SHA1 " << group.sha1 << "\n";
        for (const auto& path : group.files) out << "  " << path << "\n";
        out << "\n";
    }
    return out.str();
}
