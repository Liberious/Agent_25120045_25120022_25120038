#pragma once
#include "core/types.h"

class LLMClient {
public:
    virtual ~LLMClient() = default;
    virtual LLMResponse chat(const std::vector<Message>& messages, const std::vector<ToolSpec>& tools) = 0;
};
