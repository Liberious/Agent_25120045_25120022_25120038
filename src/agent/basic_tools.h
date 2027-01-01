#pragma once
#include "core/tool.h"

class CalculatorTool : public Tool {
public:
    std::string name() const override { return "calculator"; }
    std::string description() const override { return "Evaluate + - * / and parentheses"; }
    nlohmann::json parameters() const override {
        return {{"type", "object"},
                {"properties", {{"expression", {{"type", "string"}}}}},
                {"required", {"expression"}}};
    }
    ToolResult execute(const nlohmann::json& arguments) override;
};

class GetTimeTool : public Tool {
public:
    std::string name() const override { return "get_time"; }
    std::string description() const override { return "Get the current local date and time"; }
    nlohmann::json parameters() const override {
        return {{"type", "object"}, {"properties", nlohmann::json::object()}};
    }
    ToolResult execute(const nlohmann::json& arguments) override;
};