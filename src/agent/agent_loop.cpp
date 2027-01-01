#include "agent/agent_loop.h"
#include <exception>
#include <iostream>

using Clock = std::chrono::steady_clock;

static long long ms_since(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
}

static Action decide(const LLMResponse& reply) {
    if (reply.tool_calls.empty()) return FinalAnswer{reply.content};
    return CallTools{reply.content, reply.tool_calls};
}

LLMResponse AgentLoop::observe(const std::vector<Message>& history) {
    return client_.chat(history, tools_.specs());
}

ToolResult AgentLoop::act(const ToolCall& call) {
    if (call.arguments.is_discarded()) return {false, "Invalid JSON arguments"};
    try {
        return tools_.run(call);
    } catch (const std::exception& e) {
        return {false, e.what()};
    }
}

void AgentLoop::record(AgentResult& result, Step step) {
    step.step_id = static_cast<int>(result.steps.size());
    if (hook_) hook_(step);
    result.steps.push_back(std::move(step));
}

bool AgentLoop::handle(const FinalAnswer& answer, Turn& turn) {
    turn.result.final_answer = answer.text;
    record(turn.result,
           {0, answer.text, std::nullopt, "", turn.tokens, ms_since(turn.start)});
    return true;
}

bool AgentLoop::handle(const CallTools& request, Turn& turn) {
    Message assistant{"assistant", request.thought};
    assistant.tool_calls = request.calls;
    for (auto& call : assistant.tool_calls)
        if (call.arguments.is_discarded()) call.arguments = nlohmann::json::object();
    turn.history.push_back(assistant);

    for (const auto& call : request.calls) {
        const ToolResult output = act(call);
        Message tool_message{"tool", output.output};
        tool_message.tool_call_id = call.id;
        turn.history.push_back(tool_message);
        record(turn.result, {0, request.thought, call, output.output, turn.tokens,
                             ms_since(turn.start)});
        turn.tokens = 0;  // tránh cộng token hai lần
        turn.start = Clock::now();

        const LoopStatus status = turn.detector.check(call);
        if (status != LoopStatus::Ok) std::cerr << "[loop] repeated call: " << call.name << '\n';
        if (status == LoopStatus::Critical) {
            turn.result.loop_detected = true;
            return true;
        }
    }
    return false;
}

AgentResult AgentLoop::run(const std::string& system_prompt, const std::string& instruction,
                           int max_steps) {
    Turn turn{{{"system", system_prompt}, {"user", instruction}}, {}, LoopDetector(loop_config_)};

    for (int i = 0; i < max_steps; ++i) {
        turn.start = Clock::now();
        const LLMResponse reply = observe(turn.history);
        turn.tokens = reply.tokens_used;
        const Action action = decide(reply);
        if (std::visit([&](const auto& a) { return handle(a, turn); }, action))
            return turn.result;
    }
    turn.result.hit_max_steps = true;
    return turn.result;
}