#pragma once
#include <cstdint>
#include <string>

class Progress {
public:
    Progress(std::uintmax_t total_files, std::uintmax_t total_bytes);
    ~Progress();
    void update(std::uintmax_t files_done, std::uintmax_t bytes_done,
                const std::string& operation);
    void finish();
private:
    std::uintmax_t total_files_{};
    std::uintmax_t total_bytes_{};
    bool interactive_{};
    bool color_{};
    bool finished_{false};
    long long last_draw_ms_{0};
};
