#include "harness/harness_runner.h"
#include "harness/task_loader.h"

#include <exception>
#include <fstream>
#include <iostream>

class FakeAgent : public AgentRunner {
public:
    void set_step_hook(std::function<void(const Step&)> new_hook) override {
        hook = new_hook;
    }

    AgentResult run(const std::string&, const std::string&, int) override {
        std::ofstream file("result.txt");
        file << "255\n";

        Step step;
        step.thought = "Fake step";
        step.tool_result = "255";
        step.tokens_used = 10;
        step.latency_ms = 5;
        const bool has_hook = static_cast<bool>(hook);
        if (has_hook) {
            hook(step);
        }

        AgentResult result;
        result.final_answer = "The result is 255";
        return result;
    }

private:
    std::function<void(const Step&)> hook;
};

int main() {
    try {
        SkillLoader skills;
        skills.load("skills");
        FakeAgent agent;
        SandboxEnvironment environment("trajectories/sandbox");
        HarnessRunner runner(agent, environment, skills, "fake-model", "trajectories");

        const std::vector<TaskReport> reports = runner.run_batch(load_tasks("tests/sample_tasks.json"));
        for (const TaskReport& report : reports) {
            std::cout << report.task_id << (report.evaluation.passed ? " PASS " : " FAIL ")
                      << report.evaluation.reason << '\n';
        }
        runner.export_results(reports);
        std::cout << "success_rate " << runner.success_rate(reports) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
