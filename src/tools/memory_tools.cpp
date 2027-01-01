#include "tools/memory_tools.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <format>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

// unique_ptr tự đóng database và statement, kể cả khi có exception (RAII)
struct DatabaseCloser {
    void operator()(sqlite3* database) const { sqlite3_close(database); }
};

struct StatementFinalizer {
    void operator()(sqlite3_stmt* statement) const { sqlite3_finalize(statement); }
};

using Database = std::unique_ptr<sqlite3, DatabaseCloser>;
using Statement = std::unique_ptr<sqlite3_stmt, StatementFinalizer>;

[[noreturn]] void fail(sqlite3* database) {
    throw std::runtime_error(std::format("SQLite error: {}", sqlite3_errmsg(database)));
}

Statement prepare(sqlite3* database, const char* sql) {
    sqlite3_stmt* raw = nullptr;
    const int status = sqlite3_prepare_v2(database, sql, -1, &raw, nullptr);
    Statement statement(raw);
    const bool failed = status != SQLITE_OK;
    if (failed) {
        fail(database);
    }
    return statement;
}

Database open_database(const std::string& path) {
    sqlite3* raw = nullptr;
    const int status = sqlite3_open(path.c_str(), &raw);
    Database database(raw);
    const bool open_failed = status != SQLITE_OK;
    if (open_failed) {
        fail(database.get());
    }
    const Statement create = prepare(database.get(),
        "CREATE TABLE IF NOT EXISTS memory (id INTEGER PRIMARY KEY, content TEXT NOT NULL)");
    const bool create_failed = sqlite3_step(create.get()) != SQLITE_DONE;
    if (create_failed) {
        fail(database.get());
    }
    return database;
}

// Chỉ đổi được chữ hoa ASCII, chữ tiếng Việt có dấu giữ nguyên
std::string to_lower(std::string text) {
    for (char& character : text) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return text;
}

std::vector<std::string> split_words(const std::string& text) {
    std::istringstream stream(to_lower(text));
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

nlohmann::json single_string_schema(const std::string& key, const std::string& description) {
    return {{"type", "object"},
            {"properties", {{key, {{"type", "string"}, {"description", description}}}}},
            {"required", {key}}};
}

}

MemorySaveTool::MemorySaveTool(std::string database_path)
    : database_path(std::move(database_path)) {}

std::string MemorySaveTool::name() const {
    return "memory_save";
}

std::string MemorySaveTool::description() const {
    return "Save a piece of information to long-term memory.";
}

nlohmann::json MemorySaveTool::parameters() const {
    return single_string_schema("content", "Information to remember");
}

ToolResult MemorySaveTool::execute(const nlohmann::json& arguments) {
    const std::string content = arguments.at("content").get<std::string>();
    const bool is_blank = split_words(content).empty();
    if (is_blank) {
        return ToolResult{false, "Content must not be empty"};
    }
    const Database database = open_database(database_path);
    const Statement insert = prepare(database.get(), "INSERT INTO memory (content) VALUES (?)");
    // Dùng tham số ? thay vì ghép chuỗi để tránh SQL injection
    const bool bind_failed =
        sqlite3_bind_text(insert.get(), 1, content.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK;
    if (bind_failed) {
        fail(database.get());
    }
    const bool insert_failed = sqlite3_step(insert.get()) != SQLITE_DONE;
    if (insert_failed) {
        fail(database.get());
    }
    return ToolResult{true, "Saved to memory"};
}

MemorySearchTool::MemorySearchTool(std::string database_path)
    : database_path(std::move(database_path)) {}

std::string MemorySearchTool::name() const {
    return "memory_search";
}

std::string MemorySearchTool::description() const {
    return "Search long-term memory by keywords. Returns up to 5 matching entries.";
}

nlohmann::json MemorySearchTool::parameters() const {
    return single_string_schema("query", "Keywords to search for");
}

ToolResult MemorySearchTool::execute(const nlohmann::json& arguments) {
    const std::vector<std::string> words = split_words(arguments.at("query").get<std::string>());
    const bool is_blank = words.empty();
    if (is_blank) {
        return ToolResult{false, "Query must not be empty"};
    }
    const Database database = open_database(database_path);
    const Statement select = prepare(database.get(), "SELECT content FROM memory ORDER BY id DESC");

    // Mỗi phần tử gồm số từ khóa khớp và nội dung
    std::vector<std::pair<int, std::string>> matches;
    int status = sqlite3_step(select.get());
    while (status == SQLITE_ROW) {
        const std::string content = reinterpret_cast<const char*>(sqlite3_column_text(select.get(), 0));
        const std::string lowered = to_lower(content);
        const int score = static_cast<int>(std::ranges::count_if(words, [&](const std::string& word) {
            return lowered.contains(word);
        }));
        const bool is_match = score > 0;
        if (is_match) {
            matches.emplace_back(score, content);
        }
        status = sqlite3_step(select.get());
    }
    const bool read_failed = status != SQLITE_DONE;
    if (read_failed) {
        fail(database.get());
    }

    // Khớp nhiều từ hơn đứng trước, bằng điểm thì mục mới hơn đứng trước
    std::ranges::stable_sort(matches, std::ranges::greater{}, &std::pair<int, std::string>::first);

    const std::size_t result_limit = 5;
    const std::size_t count = std::min(matches.size(), result_limit);
    std::string output;
    for (std::size_t index = 0; index < count; ++index) {
        output += std::format("- {}\n", matches[index].second);
    }
    const bool found_nothing = output.empty();
    return ToolResult{true, found_nothing ? "No matching memory" : output};
}
