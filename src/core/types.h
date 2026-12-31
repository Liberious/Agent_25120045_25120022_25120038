#pragma once
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

struct ToolCall {
    std::string id;
    std::string name;
    nlohmann::json arguments;
};

struct ToolSpec {
    std::string name;
    std::string description;
    nlohmann::json parameters;
};

struct ToolResult {
    bool success = false;
    std::string output;
};

struct Message {
    std::string role;
    std::string content;
    std::vector<std::string> images;
    std::vector<ToolCall> tool_calls;
    std::string tool_call_id;
};

struct LLMResponse {
    std::string content;
    std::vector<ToolCall> tool_calls;
    int tokens_used = 0;
};

struct Step {
    int step_id = 0;
    std::string thought;
    std::optional<ToolCall> action;
    std::string tool_result;
    int tokens_used = 0;
    long long latency_ms = 0;
};

struct AgentResult {
    std::string final_answer;
    bool hit_max_steps = false;
    bool loop_detected = false;
    std::vector<Step> steps;
};

struct Task {
    std::string id;
    std::string description;
    std::string instruction;
    std::string eval_type;
    std::string eval_script;
    int max_steps = 10;
};

struct EvalResult {
    bool passed = false;
    std::optional<double> score;
    std::string reason;
};
