#include "tools/file_tools.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>

namespace {

// Chuỗi từ LLM là UTF-8, cần chuyển đúng để tên file tiếng Việt chạy được trên Windows
std::filesystem::path to_path(const std::string& text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

std::string to_text(const std::filesystem::path& path) {
    const std::u8string utf8 = path.generic_u8string();
    return std::string(utf8.begin(), utf8.end());
}

nlohmann::json string_property(const std::string& description) {
    return {{"type", "string"}, {"description", description}};
}

}

std::string ReadFileTool::name() const {
    return "read_file";
}

std::string ReadFileTool::description() const {
    return "Read a text file and return its content.";
}

nlohmann::json ReadFileTool::parameters() const {
    return {{"type", "object"},
            {"properties", {{"path", string_property("File path")}}},
            {"required", {"path"}}};
}

ToolResult ReadFileTool::execute(const nlohmann::json& arguments) {
    const std::string path = arguments.at("path").get<std::string>();
    const std::filesystem::path file = to_path(path);
    const bool is_file = std::filesystem::is_regular_file(file);
    if (!is_file) {
        return ToolResult{false, std::format("File not found: {}", path)};
    }
    // Giới hạn kích thước để không làm đầy context của model
    const std::uintmax_t size_limit = 20000;
    const bool is_too_large = std::filesystem::file_size(file) > size_limit;
    if (is_too_large) {
        return ToolResult{false, std::format("File is larger than {} bytes: {}", size_limit, path)};
    }
    std::ifstream input(file, std::ios::binary);
    const bool is_open = input.is_open();
    if (!is_open) {
        return ToolResult{false, std::format("Cannot open file: {}", path)};
    }
    const std::string content{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    // dump() ném exception nếu nội dung không phải UTF-8 (ví dụ file nhị phân)
    static_cast<void>(nlohmann::json(content).dump());
    return ToolResult{true, content};
}

std::string WriteFileTool::name() const {
    return "write_file";
}

std::string WriteFileTool::description() const {
    return "Create or overwrite a text file. Missing parent folders are created.";
}

nlohmann::json WriteFileTool::parameters() const {
    return {{"type", "object"},
            {"properties", {{"path", string_property("File path")},
                            {"content", string_property("Text to write")}}},
            {"required", {"path", "content"}}};
}

ToolResult WriteFileTool::execute(const nlohmann::json& arguments) {
    const std::string path = arguments.at("path").get<std::string>();
    const std::string content = arguments.at("content").get<std::string>();
    const std::filesystem::path file = to_path(path);
    const std::filesystem::path parent = file.parent_path();
    const bool has_parent = !parent.empty();
    if (has_parent) {
        std::filesystem::create_directories(parent);
    }
    std::ofstream output(file, std::ios::binary);
    const bool is_open = output.is_open();
    if (!is_open) {
        return ToolResult{false, std::format("Cannot open file for writing: {}", path)};
    }
    output << content;
    output.close();
    const bool write_failed = output.fail();
    if (write_failed) {
        return ToolResult{false, std::format("Cannot write file: {}", path)};
    }
    return ToolResult{true, std::format("Wrote {} bytes to {}", content.size(), path)};
}

std::string ListDirectoryTool::name() const {
    return "list_directory";
}

std::string ListDirectoryTool::description() const {
    return "List files and folders in a directory. Folder names end with '/'.";
}

nlohmann::json ListDirectoryTool::parameters() const {
    return {{"type", "object"},
            {"properties", {{"path", string_property("Directory path, default is '.'")}}}};
}

ToolResult ListDirectoryTool::execute(const nlohmann::json& arguments) {
    const std::string path = arguments.value("path", ".");
    const std::filesystem::path directory = to_path(path);
    const bool is_directory = std::filesystem::is_directory(directory);
    if (!is_directory) {
        return ToolResult{false, std::format("Directory not found: {}", path)};
    }
    std::string listing;
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        const std::string suffix = entry.is_directory() ? "/" : "";
        listing += std::format("{}{}\n", to_text(entry.path().filename()), suffix);
    }
    const bool is_empty = listing.empty();
    return ToolResult{true, is_empty ? "(empty directory)" : listing};
}
