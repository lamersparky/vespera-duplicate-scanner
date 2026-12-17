#include "scanner.h"
#include "report.h"
#include "terminal.h"
#include <filesystem>
#include <iostream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) == "--help")) {
        std::cout << "Usage: vespera-duplicate-scanner [STARTING_DIRECTORY]\n"
                     "Recursively SHA-1 hashes regular files and reports confirmed duplicates.\n";
        return argc > 2 ? 2 : 0;
    }

    std::error_code ec;
    const fs::path launch_dir = fs::current_path(ec);
    if (ec) {
        std::cerr << "Error: cannot determine launch directory.\n";
        return 1;
    }
    const fs::path start_dir = argc == 2 ? fs::path(argv[1]) : launch_dir;
    std::cout << "Vespera Duplicate Scanner 1.0.0\n"
              << "Starting directory: " << fs::absolute(start_dir, ec).lexically_normal().string()
              << "\n\n";
    const ScanResult result = run_scan(start_dir);
    if (!result.complete) return 1;

    if (ask_save_report()) {
        const fs::path report_path = launch_dir / "duplicates_found.txt";
        std::string error;
        if (write_report_atomic(report_path, result, error))
            std::cout << "Report saved: " << report_path.string() << "\n";
        else
            std::cerr << "Error saving report: " << error << "\n";
    }

    const std::string report = make_human_report(result, fs::absolute(start_dir, ec).lexically_normal());
    if (!display_with_less(report)) std::cout << report;
    return 0;
}
