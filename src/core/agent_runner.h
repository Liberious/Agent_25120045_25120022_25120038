#pragma once
#include "core/types.h"
#include <functional>

class AgentRunner {
public:
    virtual ~AgentRunner() = default;
    virtual void set_step_hook(std::function<void(const Step&)> hook) = 0;
    virtual AgentResult run(const std::string& system_prompt, const std::string& instruction, int max_steps) = 0;
};
