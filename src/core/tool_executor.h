#pragma once
#include "core/types.h"

class ToolExecutor {
public:
    virtual ~ToolExecutor() = default;
    virtual std::vector<ToolSpec> specs() const = 0;
    virtual ToolResult run(const ToolCall& call) = 0;
};
