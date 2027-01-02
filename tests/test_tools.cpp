#include "tools/default_tools.h"
#include "tools/exec_tool.h"
#include "tools/web_search_tool.h"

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

    check("memory_save works", call(registry, "memory_save", {{"content", "The project code is 5521"}}).success);
    call(registry, "memory_save", {{"content", "Meeting is on Monday"}});
    const ToolResult found = call(registry, "memory_search", {{"query", "PROJECT code"}});
    check("memory_search finds entry", found.output == "- The project code is 5521\n");
    check("memory_search no match", call(registry, "memory_search", {{"query", "banana"}}).output == "No matching memory");
    check("empty memory fails", !call(registry, "memory_save", {{"content", "  "}}).success);

    // Thư mục khác phải có memory khác, giống mỗi task trong sandbox
    std::filesystem::create_directories("other");
    std::filesystem::current_path("other");
    check("memory is per folder", call(registry, "memory_search", {{"query", "code"}}).output == "No matching memory");
    std::filesystem::current_path(folder);

    check("exec returns output", call(registry, "exec", {{"command", "echo 'a b'"}}).output == "a b\n");
    const ToolResult failed = call(registry, "exec", {{"command", "echo oops >&2; exit 3"}});
    check("exec reports error", !failed.success && failed.output == "Exit code 3\noops\n");
    check("exec handles non UTF-8", call(registry, "exec", {{"command", "printf '\\377'"}}).output == "\xEF\xBF\xBD");
    ExecTool quick(1);
    check("exec times out", !quick.execute({{"command", "sleep 5"}}).success);

    const nlohmann::json duck = {{"AbstractText", "A language"}, {"AbstractURL", "u"}};
    check("duckduckgo format", WebSearchTool::format_duckduckgo(duck) == "A language (u)\n");
    const nlohmann::json searx = {{"results", {{{"title", "T"}, {"content", "C"}, {"url", "u"}}}}};
    check("searxng format", WebSearchTool::format_searxng(searx) == "- T: C (u)\n");
    check("empty query fails", !call(registry, "web_search", {{"query", ""}}).success);

    registry.deny({"write_file"});
    check("deny blocks tool", !call(registry, "write_file", {{"path", "b.txt"}, {"content", "x"}}).success);
    check("deny hides spec", registry.specs().size() == 7);

    registry.allow({"read_file", "write_file"});
    check("allow limits tools", registry.specs().size() == 1);

    std::filesystem::current_path(previous);
    std::filesystem::remove_all(folder);
    return failures == 0 ? 0 : 1;
}
