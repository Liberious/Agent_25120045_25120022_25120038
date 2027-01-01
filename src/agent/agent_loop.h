#pragma once
#include "core/agent_runner.h"
#include "core/llm_client.h"
#include "core/tool_executor.h"

class AgentLoop : public AgentRunner {
public:
    AgentLoop(LLMClient& client, ToolExecutor& tools) : client_(client), tools_(tools) {}
    void set_step_hook(std::function<void(const Step&)> hook) override { hook_ = std::move(hook); }
    AgentResult run(const std::string& system_prompt, const std::string& instruction,
                    int max_steps) override;

protected:  // Template Method: lớp con có thể override 2 bước này
    virtual LLMResponse observe(const std::vector<Message>& history);
    virtual ToolResult act(const ToolCall& call);

private:
    void record(AgentResult& result, Step step);
    LLMClient& client_;
    ToolExecutor& tools_;
    std::function<void(const Step&)> hook_;
};