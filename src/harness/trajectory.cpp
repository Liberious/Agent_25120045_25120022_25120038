#include "harness/trajectory.h"

#include <fstream>
#include <stdexcept>

namespace {

nlohmann::json action_to_json(const std::optional<ToolCall>& action) {
    const bool has_action = action.has_value();
    if (!has_action) {
        return nullptr;
    }
    nlohmann::json result;
    result["type"] = "tool_call";
    result["tool"] = action->name;
    result["args"] = action->arguments;
    return result;
}

nlohmann::json step_to_json(const Step& step) {
    nlohmann::json result;
    result["step_id"] = step.step_id;
    result["thought"] = step.thought;
    result["action"] = action_to_json(step.action);
    result["tool_result"] = step.tool_result;
    result["tokens_used"] = step.tokens_used;
    result["latency_ms"] = step.latency_ms;
    return result;
}

}

Trajectory::Trajectory(const std::string& task_id, const std::string& model)
    : task_id(task_id), model(model) {
}

void Trajectory::add_step(const Step& step) {
    steps.push_back(step);
}

void Trajectory::set_success(bool value) {
    success = value;
}

nlohmann::json Trajectory::to_json() const {
    int total_tokens = 0;
    long long total_time_ms = 0;
    nlohmann::json step_list = nlohmann::json::array();
    for (const Step& step : steps) {
        total_tokens += step.tokens_used;
        total_time_ms += step.latency_ms;
        step_list.push_back(step_to_json(step));
    }

    nlohmann::json result;
    result["task_id"] = task_id;
    result["model"] = model;
    result["success"] = success;
    result["total_tokens"] = total_tokens;
    result["total_time_ms"] = total_time_ms;
    result["steps"] = step_list;
    return result;
}

std::filesystem::path Trajectory::save(const std::filesystem::path& directory) const {
    std::filesystem::create_directories(directory);
    const std::filesystem::path file = directory / ("trajectory_" + task_id + ".json");

    std::ofstream output(file);
    const bool is_open = output.is_open();
    if (!is_open) {
        throw std::runtime_error("Cannot write trajectory: " + file.string());
    }
    output << to_json().dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
    return file;
}
