#pragma once
#include "core/agent_runner.h"
#include "core/llm_client.h"
#include "harness/environment.h"
#include "harness/skill_loader.h"

#include <filesystem>

struct TaskReport {
    std::string task_id;
    EvalResult evaluation;
    bool hit_max_steps = false;
    bool loop_detected = false;
    int steps = 0;
    int total_tokens = 0;
    long long total_time_ms = 0;
};

class HarnessRunner {
public:
    HarnessRunner(AgentRunner& agent, Environment& environment, const SkillLoader& skills,
                  const std::string& model, const std::filesystem::path& output_directory);

    void set_judge(LLMClient& client);
    TaskReport run(const Task& task);
    std::vector<TaskReport> run_batch(const std::vector<Task>& tasks);
    double success_rate(const std::vector<TaskReport>& reports) const;
    void export_results(const std::vector<TaskReport>& reports) const;

private:
    AgentRunner& agent;
    Environment& environment;
    const SkillLoader& skills;
    std::string model;
    std::filesystem::path output_directory;
    LLMClient* judge = nullptr;
};
