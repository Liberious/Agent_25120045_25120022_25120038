#include "harness/functional_evaluator.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>

FunctionalEvaluator::FunctionalEvaluator(const std::string& shell)
    : shell(shell) {
}

EvalResult FunctionalEvaluator::evaluate(const Task& task, const AgentResult&) const {
    EvalResult evaluation;
    const bool has_script = !task.eval_script.empty();
    if (!has_script) {
        evaluation.reason = "Empty eval_script";
        return evaluation;
    }

    const std::filesystem::path shell_path(shell);
    const bool shell_missing = shell_path.has_parent_path() && !std::filesystem::exists(shell_path);
    if (shell_missing) {
        evaluation.reason = "Shell not found: " + shell;
        return evaluation;
    }

    const std::string script_name = ".eval_script.sh";
    std::ofstream script(script_name, std::ios::binary);
    const bool is_open = script.is_open();
    if (!is_open) {
        throw std::runtime_error("Cannot write " + script_name);
    }
    script << "export PATH=/usr/bin:$PATH\n" << task.eval_script << "\n";
    script.close();

    const std::string command = shell + " " + script_name;
    const int exit_code = std::system(command.c_str());
    std::filesystem::remove(script_name);

    evaluation.passed = exit_code == 0;
    evaluation.score = evaluation.passed ? 1.0 : 0.0;
    evaluation.reason = evaluation.passed ? "Script succeeded" : "Script failed";
    return evaluation;
}
