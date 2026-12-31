#include "harness/skill_loader.h"

#include <exception>
#include <iostream>

int main() {
    try {
        SkillLoader loader;
        loader.load("skills");
        std::cout << loader.build_prompt("Read a file");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
