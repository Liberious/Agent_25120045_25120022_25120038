#include "harness/evaluator_factory.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

void print_result(const Task& task, const AgentResult& result) {
    const std::unique_ptr<Evaluator> evaluator = make_evaluator(task.eval_type);
    const EvalResult evaluation = evaluator->evaluate(task, result);
    std::cout << task.id << (evaluation.passed ? " PASS " : " FAIL ") << evaluation.reason << '\n';
}

int main() {
    try {
        AgentResult result;
        result.final_answer = "The result is 255";

        Task keyword_task;
        keyword_task.id = "keyword_task";
        keyword_task.eval_type = "keyword";
        keyword_task.eval_script = "255, result";
        print_result(keyword_task, result);

        std::ofstream file("result.txt");
        file << "255\n";
        file.close();

        Task functional_task;
        functional_task.id = "functional_task";
        functional_task.eval_type = "functional";
        functional_task.eval_script = "test -f result.txt && grep 255 result.txt && echo PASS";
        print_result(functional_task, result);

        std::filesystem::remove("result.txt");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
