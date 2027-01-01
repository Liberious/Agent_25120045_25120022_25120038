#pragma once
#include "core/tool.h"
#include "core/tool_executor.h"
#include "tools/registry.h"

#include <set>

class ToolRegistry : public ToolExecutor {
public:
    bool add(std::unique_ptr<Tool> tool);

    // Danh sách allow rỗng nghĩa là cho phép tất cả. deny được ưu tiên hơn allow.
    void allow(const std::vector<std::string>& names);
    void deny(const std::vector<std::string>& names);

    std::vector<ToolSpec> specs() const override;
    ToolResult run(const ToolCall& call) override;

private:
    bool is_permitted(const std::string& name) const;

    Registry<Tool> tools;
    std::set<std::string> allowed;
    std::set<std::string> denied;
};
