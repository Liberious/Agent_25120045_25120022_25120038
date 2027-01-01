#pragma once
#include "core/tool.h"

class ReadFileTool : public Tool {
public:
    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;
};

class WriteFileTool : public Tool {
public:
    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;
};

class ListDirectoryTool : public Tool {
public:
    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;
};
