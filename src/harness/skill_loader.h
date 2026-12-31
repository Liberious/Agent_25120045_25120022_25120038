#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct Skill {
    std::string name;
    std::vector<std::string> keywords;
    std::string content;
};

class SkillLoader {
public:
    SkillLoader() = default;
    SkillLoader(const SkillLoader&) = delete("SkillLoader owns the loaded skills, pass it by reference");

    void load(const std::filesystem::path& directory);
    std::vector<Skill> select(const std::string& task) const;
    std::string build_prompt(const std::string& task) const;

private:
    std::vector<Skill> skills;
};
