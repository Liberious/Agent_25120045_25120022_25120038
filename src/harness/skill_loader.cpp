#include "harness/skill_loader.h"
#include "harness/text_utils.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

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

bool is_word_char(char c) {
    const unsigned char byte = static_cast<unsigned char>(c);
    const bool is_part = std::isalnum(byte) != 0 || byte >= 128;
    return is_part;
}

bool contains_word(const std::string& text, const std::string& keyword) {
    std::string::size_type position = text.find(keyword);
    while (position != std::string::npos) {
        const std::string::size_type end = position + keyword.length();
        const bool starts_word = position == 0 || !is_word_char(text[position - 1]);
        const bool ends_word = end == text.length() || !is_word_char(text[end]);
        const bool is_whole_word = starts_word && ends_word;
        if (is_whole_word) {
            return true;
        }
        position = text.find(keyword, position + 1);
    }
    return false;
}

bool matches(const Skill& skill, const std::string& lowered_task) {
    for (const std::string& keyword : skill.keywords) {
        const bool found = contains_word(lowered_task, keyword);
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
