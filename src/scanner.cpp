#include "scanner.h"
#include "progress.h"
#include <openssl/evp.h>
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <system_error>
#include <sys/stat.h>

namespace fs = std::filesystem;
namespace {
constexpr std::size_t BUFFER_SIZE = 2U * 1024U * 1024U;

bool is_regular_nofollow(const fs::directory_entry& entry, std::error_code& ec) {
    const auto status = entry.symlink_status(ec);
    return !ec && fs::is_regular_file(status);
}

bool sha1_file(const fs::path& path, std::string& digest, std::uintmax_t& bytes_read) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    EVP_MD_CTX* raw = EVP_MD_CTX_new();
    if (!raw) return false;
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(raw, EVP_MD_CTX_free);
    if (EVP_DigestInit_ex(ctx.get(), EVP_sha1(), nullptr) != 1) return false;

    std::vector<char> buffer(BUFFER_SIZE);
    bytes_read = 0;
    while (in) {
        in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize got = in.gcount();
        if (got > 0) {
            if (EVP_DigestUpdate(ctx.get(), buffer.data(), static_cast<std::size_t>(got)) != 1) return false;
            bytes_read += static_cast<std::uintmax_t>(got);
        }
    }
    if (!in.eof()) return false;
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    if (EVP_DigestFinal_ex(ctx.get(), hash, &length) != 1 || length != 20U) return false;
    static constexpr char hex[] = "0123456789abcdef";
    digest.resize(40);
    for (unsigned int i = 0; i < length; ++i) {
        digest[2U * i] = hex[hash[i] >> 4U];
        digest[2U * i + 1U] = hex[hash[i] & 0x0fU];
    }
    return true;
}

bool same_contents(const fs::path& a, const fs::path& b, std::uintmax_t expected_size) {
    std::ifstream left(a, std::ios::binary), right(b, std::ios::binary);
    if (!left || !right) return false;
    std::array<char, 65536> x{}, y{};
    std::uintmax_t compared = 0;
    while (compared < expected_size) {
        const auto remaining = expected_size - compared;
        const auto amount = static_cast<std::streamsize>(
            std::min<std::uintmax_t>(remaining, static_cast<std::uintmax_t>(x.size())));
        left.read(x.data(), amount); right.read(y.data(), amount);
        if (left.gcount() != amount || right.gcount() != amount) return false;
        if (!std::equal(x.begin(), x.begin() + amount, y.begin())) return false;
        compared += static_cast<std::uintmax_t>(amount);
    }
    char extra_left = 0, extra_right = 0;
    return !left.get(extra_left) && !right.get(extra_right);
}

std::string absolute_string(const fs::path& p) {
    std::error_code ec;
    auto absolute = fs::absolute(p, ec);
    if (ec) absolute = p;
    return absolute.lexically_normal().string();
}
}

ScanResult run_scan(const fs::path& start_dir) {
    ScanResult result;
    std::error_code ec;
    if (!fs::is_directory(start_dir, ec) || ec) {
        std::cerr << "Error: starting path is not an accessible directory: " << start_dir << "\n";
        return result;
    }

    std::vector<fs::path> paths;
    fs::recursive_directory_iterator it(start_dir, fs::directory_options::skip_permission_denied, ec), end;
    while (it != end) {
        if (ec) { ec.clear(); it.increment(ec); continue; }
        std::error_code type_ec;
        if (is_regular_nofollow(*it, type_ec)) paths.push_back(it->path());
        it.increment(ec);
    }
    std::sort(paths.begin(), paths.end());
    result.stats.files_discovered = static_cast<std::uintmax_t>(paths.size());

    std::uintmax_t total_bytes = 0;
    for (const auto& path : paths) {
        std::error_code size_ec;
        const auto size = fs::file_size(path, size_ec);
        if (!size_ec && total_bytes <= UINTMAX_MAX - size) total_bytes += size;
    }

    Progress progress(result.stats.files_discovered, total_bytes);
    std::vector<ScannedFile> scanned;
    scanned.reserve(paths.size());
    std::uintmax_t bytes_done = 0;
    for (const auto& path : paths) {
        std::error_code before_ec, after_ec;
        const auto before_size = fs::file_size(path, before_ec);
        const auto before_time = fs::last_write_time(path, before_ec);
        if (before_ec) {
            ++result.stats.unreadable_files;
            progress.update(result.stats.files_hashed, bytes_done, path.filename().string());
            continue;
        }
        std::string digest;
        std::uintmax_t read = 0;
        if (!sha1_file(path, digest, read)) {
            ++result.stats.unreadable_files;
            progress.update(result.stats.files_hashed, bytes_done, path.filename().string());
            continue;
        }
        bytes_done += read;
        const auto after_size = fs::file_size(path, after_ec);
        const auto after_time = fs::last_write_time(path, after_ec);
        if (after_ec || before_size != after_size || before_time != after_time ||
            read != before_size) {
            ++result.stats.changed_files;
            ++result.stats.files_hashed;
            progress.update(result.stats.files_hashed, bytes_done, path.filename().string());
            continue;
        }
        scanned.push_back({path, absolute_string(path), std::move(digest), before_size});
        ++result.stats.files_hashed;
        progress.update(result.stats.files_hashed, bytes_done, path.filename().string());
    }
    progress.finish();

    using Key = std::pair<std::uintmax_t, std::string>;
    std::map<Key, std::vector<const ScannedFile*>> candidates;
    for (const auto& file : scanned) candidates[{file.size_bytes, file.sha1}].push_back(&file);

    std::vector<DuplicateGroup> groups;
    for (const auto& entry : candidates) {
        const auto& bucket = entry.second;
        if (bucket.size() < 2) continue;
        std::vector<std::vector<const ScannedFile*>> exact_groups;
        for (const auto* candidate : bucket) {
            bool placed = false;
            for (auto& exact : exact_groups) {
                if (same_contents(exact.front()->path, candidate->path, candidate->size_bytes)) {
                    exact.push_back(candidate);
                    placed = true;
                    break;
                }
            }
            if (!placed) exact_groups.push_back({candidate});
        }
        for (const auto& exact : exact_groups) {
            if (exact.size() < 2) continue;
            DuplicateGroup group;
            group.sha1 = exact.front()->sha1;
            group.size_bytes = exact.front()->size_bytes;
            for (const auto* f : exact) group.files.push_back(f->absolute_path);
            std::sort(group.files.begin(), group.files.end());
            groups.push_back(std::move(group));
        }
    }
    std::sort(groups.begin(), groups.end(), [](const auto& a, const auto& b) {
        if (a.sha1 != b.sha1) return a.sha1 < b.sha1;
        if (a.size_bytes != b.size_bytes) return a.size_bytes < b.size_bytes;
        return a.files < b.files;
    });
    for (std::size_t i = 0; i < groups.size(); ++i) {
        groups[i].group_id = i + 1;
        result.stats.duplicate_files += static_cast<std::uintmax_t>(groups[i].files.size());
        result.stats.potential_savings += groups[i].size_bytes *
            static_cast<std::uintmax_t>(groups[i].files.size() - 1);
    }
    result.stats.duplicate_groups = static_cast<std::uintmax_t>(groups.size());
    result.groups = std::move(groups);
    result.complete = true;
    return result;
}
