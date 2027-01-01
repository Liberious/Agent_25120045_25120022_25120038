#pragma once
#include "agent/loop_detector.h"
#include "core/agent_runner.h"
#include "core/llm_client.h"
#include "core/tool_executor.h"
#include <chrono>
#include <utility>
#include <variant>

struct FinalAnswer { std::string text; };
struct CallTools { std::string thought; std::vector<ToolCall> calls; };
using Action = std::variant<FinalAnswer, CallTools>;

class AgentLoop : public AgentRunner {
public:
    AgentLoop(LLMClient& client, ToolExecutor& tools, LoopConfig loop = {})
        : client_(client), tools_(tools), loop_config_(loop) {}
    void set_step_hook(std::function<void(const Step&)> hook) override { hook_ = std::move(hook); }
    AgentResult run(const std::string& system_prompt, const std::string& instruction,
                    int max_steps) override;

protected:  // Template Method
    virtual LLMResponse observe(const std::vector<Message>& history);
    virtual ToolResult act(const ToolCall& call);

private:
    struct Turn {
        std::vector<Message> history;
        AgentResult result;
        LoopDetector detector;
        int tokens = 0;
        std::chrono::steady_clock::time_point start;
    };
    // trả về true nếu agent phải dừng
    bool handle(const FinalAnswer& answer, Turn& turn);
    bool handle(const CallTools& request, Turn& turn);
    void record(AgentResult& result, Step step);

    LLMClient& client_;
    ToolExecutor& tools_;
    LoopConfig loop_config_;
    std::function<void(const Step&)> hook_;
};