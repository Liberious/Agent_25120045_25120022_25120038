#include "harness/system_info_tool.h"

#include <cstdint>
#include <filesystem>
#include <system_error>
#include <thread>

namespace {

std::string operating_system() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "Unknown";
#endif
}

std::uintmax_t to_megabytes(std::uintmax_t bytes) {
    const std::uintmax_t megabyte = 1024 * 1024;
    return bytes / megabyte;
}

}

std::string SystemInfoTool::name() const {
    return "system_info";
}

std::string SystemInfoTool::description() const {
    return "Get the operating system, CPU thread count, current directory and disk space in MB.";
}

nlohmann::json SystemInfoTool::parameters() const {
    nlohmann::json schema;
    schema["type"] = "object";
    schema["properties"] = nlohmann::json::object();
    return schema;
}

ToolResult SystemInfoTool::execute(const nlohmann::json&) {
    std::error_code error;
    const std::filesystem::path directory = std::filesystem::current_path(error);
    const bool directory_failed = static_cast<bool>(error);
    if (directory_failed) {
        return ToolResult{false, "Cannot read current directory: " + error.message()};
    }

    const std::filesystem::space_info disk = std::filesystem::space(directory, error);
    const bool disk_failed = static_cast<bool>(error);
    if (disk_failed) {
        return ToolResult{false, "Cannot read disk space: " + error.message()};
    }

    const std::u8string utf8_directory = directory.generic_u8string();

    nlohmann::json info;
    info["os"] = operating_system();
    info["cpu_threads"] = std::thread::hardware_concurrency();
    info["current_directory"] = std::string(utf8_directory.begin(), utf8_directory.end());
    info["disk_total_mb"] = to_megabytes(disk.capacity);
    info["disk_free_mb"] = to_megabytes(disk.available);
    return ToolResult{true, info.dump()};
}
