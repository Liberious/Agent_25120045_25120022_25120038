#include "harness/skill_loader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

char to_lower_char(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

std::string to_lower(std::string text) {
    std::ranges::transform(text, text.begin(), to_lower_char);
    return text;
}

std::string trim(const std::string& text) {
    const std::string spaces = " \t\r\n";
    const std::string::size_type first = text.find_first_not_of(spaces);
    const bool is_blank = first == std::string::npos;
    if (is_blank) {
        return "";
    }
    const std::string::size_type last = text.find_last_not_of(spaces);
    return text.substr(first, last - first + 1);
}

std::vector<std::string> split_keywords(const std::string& line) {
    std::vector<std::string> keywords;
    std::istringstream stream(line);
    std::string part;
    while (std::getline(stream, part, ',')) {
        const std::string keyword = to_lower(trim(part));
        const bool has_text = !keyword.empty();
        if (has_text) {
            keywords.push_back(keyword);
        }
    }
    return keywords;
}

std::optional<Skill> read_skill(const std::filesystem::path& file) {
    std::ifstream input(file);
    const bool is_open = input.is_open();
    if (!is_open) {
        throw std::runtime_error("Cannot open skill file: " + file.string());
    }

    std::string header;
    std::getline(input, header);

    const std::string byte_order_mark = "\xEF\xBB\xBF";
    const bool has_mark = header.starts_with(byte_order_mark);
    if (has_mark) {
        header.erase(0, byte_order_mark.length());
    }

    const std::string prefix = "keywords:";
    const bool has_prefix = to_lower(header).starts_with(prefix);
    if (!has_prefix) {
        return std::nullopt;
    }

    std::ostringstream body;
    body << input.rdbuf();

    Skill skill;
    skill.name = file.stem().string();
    skill.keywords = split_keywords(header.substr(prefix.length()));
    skill.content = trim(body.str());
    return skill;
}

bool contains(const std::string& text, const std::string& keyword) {
    const bool found = text.find(keyword) != std::string::npos;
    return found;
}

bool matches(const Skill& skill, const std::string& lowered_task) {
    for (const std::string& keyword : skill.keywords) {
        const bool found = contains(lowered_task, keyword);
        if (found) {
            return true;
        }
    }
    return false;
}

bool compare_by_name(const Skill& left, const Skill& right) {
    return left.name < right.name;
}

}

void SkillLoader::load(const std::filesystem::path& directory) {
    const bool is_folder = std::filesystem::is_directory(directory);
    if (!is_folder) {
        throw std::runtime_error("Skill folder not found: " + directory.string());
    }

    skills.clear();
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(directory)) {
        const bool is_markdown = entry.is_regular_file() && entry.path().extension() == ".md";
        if (!is_markdown) {
            continue;
        }
        const std::optional<Skill> skill = read_skill(entry.path());
        const bool is_valid = skill.has_value();
        if (is_valid) {
            skills.push_back(*skill);
        }
    }
    std::ranges::sort(skills, compare_by_name);
}

std::vector<Skill> SkillLoader::select(const std::string& task) const {
    const std::string lowered_task = to_lower(task);
    std::vector<Skill> selected;
    for (const Skill& skill : skills) {
        const bool is_match = matches(skill, lowered_task);
        if (is_match) {
            selected.push_back(skill);
        }
    }
    return selected;
}

std::string SkillLoader::build_prompt(const std::string& task) const {
    std::string prompt;
    for (const Skill& skill : select(task)) {
        prompt += "## Skill: " + skill.name + "\n" + skill.content + "\n\n";
    }
    return prompt;
}
