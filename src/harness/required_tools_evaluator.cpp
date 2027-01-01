#include "harness/required_tools_evaluator.h"
#include "harness/text_utils.h"

#include <utility>

namespace {

bool was_called(const AgentResult& result, const std::string& tool) {
    for (const Step& step : result.steps) {
        const bool is_same = step.action.has_value() && step.action->name == tool;
        if (is_same) {
            return true;
        }
    }
    return false;
}

}

RequiredToolsEvaluator::RequiredToolsEvaluator(std::unique_ptr<Evaluator> inner)
    : inner(std::move(inner)) {
}

EvalResult RequiredToolsEvaluator::evaluate(const Task& task, const AgentResult& result) const {
    const std::string prefix = "require_tools:";
    const bool has_requirement = task.eval_script.starts_with(prefix);
    if (!has_requirement) {
        return inner->evaluate(task, result);
    }

    const std::string::size_type line_end = task.eval_script.find('\n');
    const bool has_rest = line_end != std::string::npos;
    const std::string names = has_rest ? task.eval_script.substr(prefix.length(), line_end - prefix.length())
                                       : task.eval_script.substr(prefix.length());

    Task remaining = task;
    remaining.eval_script = has_rest ? task.eval_script.substr(line_end + 1) : "";
    EvalResult evaluation = inner->evaluate(remaining, result);

    std::string missing;
    for (const std::string& tool : split_keywords(names)) {
        const bool called = was_called(result, tool);
        if (!called) {
            missing += " " + tool;
        }
    }

    const bool has_missing = !missing.empty();
    if (has_missing) {
        evaluation.passed = false;
        evaluation.score = 0.0;
        evaluation.reason = "Tools not called:" + missing;
    }
    return evaluation;
}
