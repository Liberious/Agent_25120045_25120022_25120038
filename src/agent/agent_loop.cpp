#include "agent/agent_loop.h"
#include <chrono>
#include <exception>
#include <iostream>

using Clock = std::chrono::steady_clock;

static long long ms_since(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
}

LLMResponse AgentLoop::observe(const std::vector<Message>& history) {
    return client_.chat(history, tools_.specs());
}

ToolResult AgentLoop::act(const ToolCall& call) {
    if (call.arguments.is_discarded()) return {false, "Invalid JSON arguments"};
    try {
        return tools_.run(call);
    } catch (const std::exception& e) {
        return {false, e.what()};  // báo lỗi cho model thay vì crash
    }
}

void AgentLoop::record(AgentResult& result, Step step) {
    step.step_id = static_cast<int>(result.steps.size());
    if (hook_) hook_(step);
    result.steps.push_back(std::move(step));
}

AgentResult AgentLoop::run(const std::string& system_prompt, const std::string& instruction,
                           int max_steps) {
    AgentResult result;
    std::vector<Message> history{{"system", system_prompt}, {"user", instruction}};
    
    LoopDetector detector(loop_config_);
    for (int turn = 0; turn < max_steps; ++turn) {
        auto start = Clock::now();
        const LLMResponse reply = observe(history);

        if (reply.tool_calls.empty()) {  // không đòi tool nữa: xong
            result.final_answer = reply.content;
            record(result, {0, reply.content, std::nullopt, "", reply.tokens_used, ms_since(start)});
            return result;
        }

        Message assistant{"assistant", reply.content};
        assistant.tool_calls = reply.tool_calls;
        for (auto& call : assistant.tool_calls)
            if (call.arguments.is_discarded()) call.arguments = nlohmann::json::object();
        history.push_back(assistant);

        int tokens = reply.tokens_used;
        for (const auto& call : reply.tool_calls) {
            const ToolResult output = act(call);
            Message tool_message{"tool", output.output};
            tool_message.tool_call_id = call.id;
            history.push_back(tool_message);
            record(result, {0, reply.content, call, output.output, tokens, ms_since(start)});
            tokens = 0;  // tránh cộng token hai lần
            start = Clock::now();
            const LoopStatus status = detector.check(call);
            if (status != LoopStatus::Ok) std::cerr << "[loop] repeated call: " << call.name << '\n';
            if (status == LoopStatus::Critical) {
                result.loop_detected = true;
                return result;
            }
        }
    }
    result.hit_max_steps = true;
    return result;
}