#include "harness/skill_loader.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {

bool check(const SkillLoader& loader, const std::string& task, bool expected) {
    const bool selected = !loader.select(task).empty();
    const bool passed = selected == expected;
    std::cout << (passed ? "PASS " : "FAIL ") << task << '\n';
    return passed;
}

void write_sample_skill(const std::filesystem::path& directory) {
    std::filesystem::create_directories(directory);
    std::ofstream output(directory / "sample.md");
    output << "keywords: read, then\nSample instruction.\n";
}

void print_selection(const SkillLoader& loader, const std::string& task) {
    std::cout << task << " ->";
    for (const Skill& skill : loader.select(task)) {
        std::cout << ' ' << skill.name;
    }
    std::cout << '\n';
}

}

int main() {
    try {
        const std::filesystem::path directory = std::filesystem::temp_directory_path() / "agent_skill_test";
        write_sample_skill(directory);

        SkillLoader sample;
        sample.load(directory);
        int failed = 0;
        const std::vector<std::string> matching = {"read", "Read the data", "please READ.", "read_file now", "first, then stop"};
        const std::vector<std::string> other = {"already done", "a new thread", "authentication", "reading list", ""};
        for (const std::string& task : matching) {
            const bool passed = check(sample, task, true);
            if (!passed) {
                ++failed;
            }
        }
        for (const std::string& task : other) {
            const bool passed = check(sample, task, false);
            if (!passed) {
                ++failed;
            }
        }
        std::filesystem::remove_all(directory);

        SkillLoader loader;
        loader.load("skills");
        print_selection(loader, "Read both files");
        print_selection(loader, "I already have a thread");
        print_selection(loader, "Search the memory, then write it down");

        std::cout << "failed " << failed << '\n';
        return failed == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
