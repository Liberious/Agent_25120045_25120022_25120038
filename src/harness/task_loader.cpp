#include "harness/task_loader.h"

#include <fstream>
#include <stdexcept>

std::vector<Task> load_tasks(const std::filesystem::path& file) {
    std::ifstream input(file);
    const bool is_open = input.is_open();
    if (!is_open) {
        throw std::runtime_error("Cannot open task file: " + file.string());
    }

    const nlohmann::json list = nlohmann::json::parse(input);
    std::vector<Task> tasks;
    for (const nlohmann::json& item : list) {
        Task task;
        task.id = item.at("id").get<std::string>();
        task.description = item.value("description", "");
        task.instruction = item.at("instruction").get<std::string>();
        task.eval_type = item.at("eval_type").get<std::string>();
        task.eval_script = item.at("eval_script").get<std::string>();
        task.max_steps = item.value("max_steps", 10);
        tasks.push_back(task);
    }
    return tasks;
}
