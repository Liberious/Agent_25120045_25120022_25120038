#include "tools/tool_registry.h"

#include <exception>
#include <format>
#include <utility>

bool ToolRegistry::add(std::unique_ptr<Tool> tool) {
    return tools.add(std::move(tool));
}

void ToolRegistry::allow(const std::vector<std::string>& names) {
    allowed.insert(names.begin(), names.end());
}

void ToolRegistry::deny(const std::vector<std::string>& names) {
    denied.insert(names.begin(), names.end());
}

bool ToolRegistry::is_permitted(const std::string& name) const {
    const bool is_denied = denied.contains(name);
    const bool is_allowed = allowed.empty() || allowed.contains(name);
    return !is_denied && is_allowed;
}

std::vector<ToolSpec> ToolRegistry::specs() const {
    std::vector<ToolSpec> result;
    for (const Tool* tool : tools.all()) {
        const bool permitted = is_permitted(tool->name());
        if (permitted) {
            result.push_back(ToolSpec{tool->name(), tool->description(), tool->parameters()});
        }
    }
    return result;
}

ToolResult ToolRegistry::run(const ToolCall& call) {
    Tool* tool = tools.find(call.name);
    const bool is_unknown = tool == nullptr;
    if (is_unknown) {
        return ToolResult{false, std::format("Unknown tool: {}", call.name)};
    }
    const bool permitted = is_permitted(call.name);
    if (!permitted) {
        return ToolResult{false, std::format("Tool is not allowed: {}", call.name)};
    }
    try {
        return tool->execute(call.arguments);
    } catch (const std::exception& error) {
        return ToolResult{false, std::format("Tool {} failed: {}", call.name, error.what())};
    }
}
