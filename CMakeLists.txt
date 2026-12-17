cmake_minimum_required(VERSION 3.16)
project(vespera-duplicate-scanner VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_executable(vespera-duplicate-scanner
    src/main.cpp
    src/scanner.cpp
    src/progress.cpp
    src/report.cpp
    src/terminal.cpp
)
target_include_directories(vespera-duplicate-scanner PRIVATE src)
target_link_libraries(vespera-duplicate-scanner PRIVATE OpenSSL::Crypto)
target_compile_options(vespera-duplicate-scanner PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)
install(TARGETS vespera-duplicate-scanner RUNTIME DESTINATION bin)

enable_testing()
add_executable(test-report tests/test_report.cpp src/report.cpp)
target_include_directories(test-report PRIVATE src)
add_test(NAME report-json COMMAND test-report)
