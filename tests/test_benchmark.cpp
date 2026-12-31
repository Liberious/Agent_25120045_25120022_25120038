#include "harness/evaluator_factory.h"
#include "harness/task_loader.h"

#include <exception>
#include <iostream>

int main() {
    try {
        const std::vector<Task> tasks = load_tasks("benchmark/tasks.json");
        for (const Task& task : tasks) {
            make_evaluator(task.eval_type);
            std::cout << task.id << ' ' << task.description << ' ' << task.eval_type << '\n';
        }
        std::cout << tasks.size() << " tasks loaded\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
