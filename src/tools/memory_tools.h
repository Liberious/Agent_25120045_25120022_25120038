#pragma once
#include "core/tool.h"

// Đường dẫn tương đối được tính theo thư mục hiện tại lúc chạy,
// nên mỗi task trong sandbox có memory riêng.
class MemorySaveTool : public Tool {
public:
    explicit MemorySaveTool(std::string database_path = "memory.db");

    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;

private:
    std::string database_path;
};

class MemorySearchTool : public Tool {
public:
    explicit MemorySearchTool(std::string database_path = "memory.db");

    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;

private:
    std::string database_path;
};
