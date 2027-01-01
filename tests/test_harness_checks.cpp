#include "harness/evaluator_factory.h"
#include "harness/harness_runner.h"

#include <exception>
#include <iostream>
#include <stdexcept>

namespace {

class FakeAgent : public AgentRunner {
public:
    void set_step_hook(std::function<void(const Step&)>) override {
    }

    AgentResult run(const std::string&, const std::string&, int) override {
        Step step;
        step.tokens_used = 7;
        step.latency_ms = 3;
        AgentResult result;
        result.final_answer = "done";
        result.steps = {step, step};
        return result;
    }
};

class BrokenEnvironment : public Environment {
public:
    void setup(const std::string&) override {
        throw std::runtime_error("setup failed");
    }

    void teardown() override {
    }
};

int report(const std::string& label, bool passed) {
    std::cout << (passed ? "PASS " : "FAIL ") << label << '\n';
    return passed ? 0 : 1;
}

Step call_of(const std::string& tool) {
    Step step;
    step.action = ToolCall{"1", tool, nlohmann::json::object()};
    return step;
}

}

int main() {
    try {
        Task task;
        task.id = "check";
        task.instruction = "Say done";
        task.eval_type = "keyword";
        task.eval_script = "require_tools: memory_save, memory_search\ndone";

        AgentResult result;
        result.final_answer = "done";
        result.steps = {call_of("memory_save")};

        int failed = 0;
        failed += report("missing tool fails", !make_evaluator("keyword")->evaluate(task, result).passed);
        result.steps.push_back(call_of("memory_search"));
        failed += report("all tools pass", make_evaluator("keyword")->evaluate(task, result).passed);
        result.final_answer = "nothing";
        failed += report("inner check still applies", !make_evaluator("keyword")->evaluate(task, result).passed);

        SkillLoader skills;
        FakeAgent agent;
        BrokenEnvironment broken;
        HarnessRunner broken_runner(agent, broken, skills, "fake-model", "trajectories/checks");
        const std::vector<TaskReport> reports = broken_runner.run_batch({task, task});
        failed += report("batch survives setup error", reports.size() == 2 && !reports[1].evaluation.passed);

        NativeEnvironment native;
        HarnessRunner runner(agent, native, skills, "fake-model", "trajectories/checks");
        task.eval_script = "done";
        const TaskReport totals = runner.run(task);
        failed += report("report totals", totals.steps == 2 && totals.total_tokens == 14 && totals.total_time_ms == 6);

        std::cout << "failed " << failed << '\n';
        return failed == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
