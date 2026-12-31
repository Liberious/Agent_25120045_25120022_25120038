#include "harness/environment.h"

void NativeEnvironment::setup(const std::string&) {
}

void NativeEnvironment::teardown() {
}

SandboxEnvironment::SandboxEnvironment(const std::filesystem::path& root)
    : root(std::filesystem::absolute(root)) {
}

void SandboxEnvironment::setup(const std::string& task_id) {
    previous = std::filesystem::current_path();
    const std::filesystem::path folder = root / task_id;
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::filesystem::current_path(folder);
}

void SandboxEnvironment::teardown() {
    std::filesystem::current_path(previous);
}
