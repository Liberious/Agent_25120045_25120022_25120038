#include "agent/agent_loop.h"
#include "agent/basic_tools.h"
#include "client/ollama_client.h"
#include "harness/harness_runner.h"
#include "harness/task_loader.h"
#include "tools/default_tools.h"
#include "tools/tool_registry.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>

namespace {

std::string require_env(const std::string& name) {
    const char* value = std::getenv(name.c_str());
    const bool is_missing = value == nullptr || std::string(value).empty();
    if (is_missing) {
        throw std::runtime_error("Missing environment variable: " + name);
    }
    return value;
}

OllamaConfig read_config() {
    OllamaConfig config{require_env("LLM_BASE_URL"), require_env("LLM_API_KEY"), require_env("LLM_MODEL")};
    const char* temperature = std::getenv("LLM_TEMPERATURE");
    const bool has_temperature = temperature != nullptr && !std::string(temperature).empty();
    if (has_temperature) {
        config.temperature = std::stod(temperature);
    }
    const char* max_tokens = std::getenv("LLM_MAX_TOKENS");
    const bool has_max_tokens = max_tokens != nullptr && !std::string(max_tokens).empty();
    if (has_max_tokens) {
        config.max_tokens = std::stoi(max_tokens);
    }
    return config;
}

std::vector<Task> filter_tasks(const std::vector<Task>& tasks, const std::set<std::string>& wanted) {
    const bool keep_all = wanted.empty();
    if (keep_all) {
        return tasks;
    }
    std::vector<Task> selected;
    for (const Task& task : tasks) {
        const bool is_wanted = wanted.contains(task.id);
        if (is_wanted) {
            selected.push_back(task);
        }
    }
    return selected;
}

void print_report(const TaskReport& report) {
    std::cout << report.task_id << (report.evaluation.passed ? " PASS " : " FAIL ") << report.evaluation.reason;
    if (report.hit_max_steps) {
        std::cout << " [max steps]";
    }
    if (report.loop_detected) {
        std::cout << " [loop]";
    }
    std::cout << std::endl;
}

}

int main(int argc, char** argv) {
    try {
        bool use_skills = true;
        std::set<std::string> wanted;
        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            const bool is_no_skills = argument == "--no-skills";
            if (is_no_skills) {
                use_skills = false;
            } else {
                wanted.insert(argument);
            }
        }

        const OllamaConfig config = read_config();
        OllamaClient client(config);

        ToolRegistry registry;
        register_default_tools(registry);
        registry.add(std::make_unique<CalculatorTool>());
        registry.add(std::make_unique<GetTimeTool>());
        registry.deny({"exec"});
        AgentLoop agent(client, registry);

        SkillLoader skills;
        if (use_skills) {
            skills.load("skills");
        }

        const std::vector<Task> tasks = filter_tasks(load_tasks("benchmark/tasks.json"), wanted);
        const bool has_tasks = !tasks.empty();
        if (!has_tasks) {
            throw std::runtime_error("No matching tasks");
        }

        std::string output = use_skills ? "trajectories/with_skills" : "trajectories/no_skills";
        const bool is_partial = !wanted.empty();
        if (is_partial) {
            output += "/partial";
        }
        SandboxEnvironment environment("trajectories/sandbox");
        HarnessRunner runner(agent, environment, skills, config.model, output);
        runner.set_judge(client);

        std::vector<TaskReport> reports;
        for (const Task& task : tasks) {
            const TaskReport report = runner.run(task);
            print_report(report);
            reports.push_back(report);
        }
        runner.export_results(reports);
        std::cout << "success_rate " << runner.success_rate(reports) << '\n';
        std::cout << "results: " << output << "/results.json\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
