#include "report.h"
#include <cassert>
#include <string>

int main() {
    ScanResult result;
    result.complete = true;
    DuplicateGroup group;
    group.group_id = 1;
    group.sha1 = "0123456789abcdef0123456789abcdef01234567";
    group.size_bytes = 42;
    group.files = {"/tmp/a file.txt", "/tmp/quote\"and\\slash.txt"};
    result.groups.push_back(group);
    const std::string json = make_json_report(result);
    assert(json.find("\"format\": \"vespera-duplicate-report\"") != std::string::npos);
    assert(json.find("\"version\": 1") != std::string::npos);
    assert(json.find("/tmp/a file.txt") != std::string::npos);
    assert(json.find("quote\\\\\\\"and\\\\\\\\slash") != std::string::npos);
    assert(json.find("\"scan_complete\": true") != std::string::npos);
    return 0;
}
