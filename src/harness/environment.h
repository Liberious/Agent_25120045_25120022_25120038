#pragma once
#include <filesystem>
#include <string>

class Environment {
public:
    virtual ~Environment() = default;
    virtual void setup(const std::string& task_id) = 0;
    virtual void teardown() = 0;
};

class NativeEnvironment : public Environment {
public:
    void setup(const std::string& task_id) override;
    void teardown() override;
};

class SandboxEnvironment : public Environment {
public:
    explicit SandboxEnvironment(const std::filesystem::path& root);

    void setup(const std::string& task_id) override;
    void teardown() override;

private:
    std::filesystem::path root;
    std::filesystem::path previous;
};
