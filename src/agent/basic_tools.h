#pragma once
#include "core/tool.h"
#include "tools/tool_registry.h"
#include <concepts>
#include <memory>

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

template <typename T>
concept ToolType = std::derived_from<T, Tool> && std::default_initializable<T>;

template <ToolType... Ts>
void add_tools(ToolRegistry& registry) {
    (registry.add(std::make_unique<Ts>()), ...);
}