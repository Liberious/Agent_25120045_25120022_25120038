#include "tools/default_tools.h"

#include <filesystem>
#include <print>

namespace {

int failures = 0;

void check(const std::string& label, bool passed) {
    std::println("{} {}", passed ? "PASS" : "FAIL", label);
    failures += passed ? 0 : 1;
}

ToolResult call(ToolRegistry& registry, const std::string& name, const nlohmann::json& arguments) {
    return registry.run(ToolCall{"1", name, arguments});
}

}

int main() {
    const std::filesystem::path previous = std::filesystem::current_path();
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "agent_test_tools";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::filesystem::current_path(folder);

    ToolRegistry registry;
    register_default_tools(registry);

    check("system_info registered", call(registry, "system_info", nlohmann::json::object()).success);
    check("write_file creates folders", call(registry, "write_file", {{"path", "data/a.txt"}, {"content", "hello"}}).success);
    check("read_file returns content", call(registry, "read_file", {{"path", "data/a.txt"}}).output == "hello");
    check("list_directory shows file", call(registry, "list_directory", {{"path", "data"}}).output == "a.txt\n");
    check("missing file fails", !call(registry, "read_file", {{"path", "no.txt"}}).success);
    check("missing argument fails", !call(registry, "read_file", nlohmann::json::object()).success);
    check("wrong type fails", !call(registry, "read_file", {{"path", 5}}).success);
    check("unknown tool fails", !call(registry, "abc", nlohmann::json::object()).success);

    registry.deny({"write_file"});
    check("deny blocks tool", !call(registry, "write_file", {{"path", "b.txt"}, {"content", "x"}}).success);
    check("deny hides spec", registry.specs().size() == 3);

    registry.allow({"read_file", "write_file"});
    check("allow limits tools", registry.specs().size() == 1);

    std::filesystem::current_path(previous);
    std::filesystem::remove_all(folder);
    return failures == 0 ? 0 : 1;
}
