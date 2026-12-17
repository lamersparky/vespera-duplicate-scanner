#include "progress.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unistd.h>

namespace {
long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
std::string human_bytes(std::uintmax_t n) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(n);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) { value /= 1024.0; ++unit; }
    std::ostringstream out;
    out << std::fixed << std::setprecision(unit == 0 ? 0 : 2) << value << ' ' << units[unit];
    return out.str();
}
}

Progress::Progress(std::uintmax_t total_files, std::uintmax_t total_bytes)
    : total_files_(total_files), total_bytes_(total_bytes),
      interactive_(::isatty(STDERR_FILENO) != 0),
      color_(interactive_ && std::getenv("NO_COLOR") == nullptr) {}

Progress::~Progress() { finish(); }

void Progress::update(std::uintmax_t files_done, std::uintmax_t bytes_done,
                      const std::string& operation) {
    if (!interactive_ || finished_) return;
    const long long now = now_ms();
    if (now - last_draw_ms_ < 90 && files_done < total_files_) return;
    last_draw_ms_ = now;

    double ratio = 0.0;
    if (total_bytes_ > 0) ratio = std::min(1.0, static_cast<double>(bytes_done) / static_cast<double>(total_bytes_));
    else if (total_files_ > 0) ratio = std::min(1.0, static_cast<double>(files_done) / static_cast<double>(total_files_));
    const int percent = static_cast<int>(ratio * 100.0);
    constexpr int width = 28;
    const int filled = static_cast<int>(ratio * width);

    static const char* frames[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
    const auto frame = frames[(now / 90) % 10];
    std::ostringstream line;
    line << '\r';
    if (color_) line << "\033[36m";
    line << frame << " Scanning  [";
    for (int i = 0; i < width; ++i) line << (i < filled ? "█" : "░");
    line << "] " << std::setw(3) << percent << "%";
    if (color_) line << "\033[0m";
    line << "\n  Files hashed : " << files_done << " / " << total_files_
         << "\n  Data read    : " << human_bytes(bytes_done) << " / " << human_bytes(total_bytes_)
         << "\n  Operation    : " << operation << "\033[2A\033[0K";
    std::cerr << line.str() << std::flush;
}
void Progress::finish() {
    if (finished_) return;
    finished_ = true;
    if (interactive_) std::cerr << "\r\033[2K\033[2K" << std::flush;
}
