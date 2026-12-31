#pragma once
#include "core/types.h"

#include <filesystem>

class Trajectory {
public:
    Trajectory(const std::string& task_id, const std::string& model);

    void add_step(const Step& step);
    void set_success(bool success);
    nlohmann::json to_json() const;
    std::filesystem::path save(const std::filesystem::path& directory) const;

private:
    std::string task_id;
    std::string model;
    bool success = false;
    std::vector<Step> steps;
};
