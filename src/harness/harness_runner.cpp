#include "harness/harness_runner.h"
#include "harness/evaluator_factory.h"
#include "harness/trajectory.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <functional>
#include <stdexcept>

namespace {

const std::string base_prompt = "You are a helpful agent. Use the provided tools to complete the task.\n\n";

bool is_passed(const TaskReport& report) {
    return report.evaluation.passed;
}

nlohmann::json report_to_json(const TaskReport& report) {
    nlohmann::json result;
    result["task_id"] = report.task_id;
    result["passed"] = report.evaluation.passed;
    result["score"] = report.evaluation.score.value_or(0.0);
    result["reason"] = report.evaluation.reason;
    result["hit_max_steps"] = report.hit_max_steps;
    result["loop_detected"] = report.loop_detected;
    result["steps"] = report.steps;
    result["total_tokens"] = report.total_tokens;
    result["total_time_ms"] = report.total_time_ms;
    return result;
}

}

HarnessRunner::HarnessRunner(AgentRunner& agent, Environment& environment, const SkillLoader& skills,
                             const std::string& model, const std::filesystem::path& output_directory)
    : agent(agent), environment(environment), skills(skills), model(model),
      output_directory(std::filesystem::absolute(output_directory)) {
}

void HarnessRunner::set_judge(LLMClient& client) {
    judge = &client;
}

TaskReport HarnessRunner::run(const Task& task) {
    TaskReport report;
    report.task_id = task.id;
    Trajectory trajectory(task.id, model);

    try {
        environment.setup(task.id);
        agent.set_step_hook(std::bind_front(&Trajectory::add_step, &trajectory));
        const std::string prompt = base_prompt + skills.build_prompt(task.instruction);
        const AgentResult result = agent.run(prompt, task.instruction, task.max_steps);
        report.hit_max_steps = result.hit_max_steps;
        report.loop_detected = result.loop_detected;
        report.steps = static_cast<int>(result.steps.size());
        for (const Step& step : result.steps) {
            report.total_tokens += step.tokens_used;
            report.total_time_ms += step.latency_ms;
        }
        report.evaluation = make_evaluator(task.eval_type, judge)->evaluate(task, result);
    } catch (const std::exception& error) {
        report.evaluation.passed = false;
        report.evaluation.reason = std::string("Error: ") + error.what();
    }
    agent.set_step_hook(nullptr);
    environment.teardown();

    trajectory.set_success(report.evaluation.passed);
    try {
        trajectory.save(output_directory);
    } catch (const std::exception& error) {
        report.evaluation.reason += std::string(" (trajectory not saved: ") + error.what() + ")";
    }
    return report;
}

std::vector<TaskReport> HarnessRunner::run_batch(const std::vector<Task>& tasks) {
    std::vector<TaskReport> reports;
    for (const Task& task : tasks) {
        reports.push_back(run(task));
    }
    return reports;
}

double HarnessRunner::success_rate(const std::vector<TaskReport>& reports) const {
    const bool is_empty = reports.empty();
    if (is_empty) {
        return 0.0;
    }
    const long long passed = std::ranges::count_if(reports, is_passed);
    return static_cast<double>(passed) / static_cast<double>(reports.size());
}

void HarnessRunner::export_results(const std::vector<TaskReport>& reports) const {
    nlohmann::json task_list = nlohmann::json::array();
    for (const TaskReport& report : reports) {
        task_list.push_back(report_to_json(report));
    }

    nlohmann::json result;
    result["model"] = model;
    result["total"] = reports.size();
    result["success_rate"] = success_rate(reports);
    result["tasks"] = task_list;

    std::filesystem::create_directories(output_directory);
    const std::filesystem::path file = output_directory / "results.json";
    std::ofstream output(file);
    const bool is_open = output.is_open();
    if (!is_open) {
        throw std::runtime_error("Cannot write results: " + file.string());
    }
    output << result.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}
