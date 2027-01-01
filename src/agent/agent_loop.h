#pragma once
#include "core/agent_runner.h"
#include "core/llm_client.h"
#include "core/tool_executor.h"
#include "agent/loop_detector.h"

class AgentLoop : public AgentRunner {
public:
    AgentLoop(LLMClient& client, ToolExecutor& tools, LoopConfig loop = {})
        : client_(client), tools_(tools), loop_config_(loop) {}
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
    LoopConfig loop_config_;
    std::function<void(const Step&)> hook_;
};