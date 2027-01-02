#include "tools/exec_tool.h"

#include <array>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace {

#ifdef _WIN32
// Dùng đường dẫn đầy đủ để không gọi nhầm bash của WSL
const std::string shell = "C:\\msys64\\usr\\bin\\bash.exe";

FILE* open_pipe(const std::string& command) { return _popen(command.c_str(), "r"); }

int close_pipe(FILE* pipe) { return _pclose(pipe); }
#else
const std::string shell = "bash";

FILE* open_pipe(const std::string& command) { return popen(command.c_str(), "r"); }

int close_pipe(FILE* pipe) {
    const int status = pclose(pipe);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}
#endif

// Thay các byte không phải UTF-8 bằng ký tự U+FFFD, nếu không JSON sẽ ném exception
std::string to_valid_utf8(const std::string& text) {
    const std::string dumped =
        nlohmann::json(text).dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    return nlohmann::json::parse(dumped).get<std::string>();
}

}

ExecTool::ExecTool(int timeout_seconds) : timeout_seconds(timeout_seconds) {}

std::string ExecTool::name() const {
    return "exec";
}

std::string ExecTool::description() const {
    return "Run a bash command in the current directory and return stdout and stderr.";
}

nlohmann::json ExecTool::parameters() const {
    return {{"type", "object"},
            {"properties", {{"command", {{"type", "string"}, {"description", "Bash command"}}}}},
            {"required", {"command"}}};
}

ToolResult ExecTool::execute(const nlohmann::json& arguments) {
    const std::string command = arguments.at("command").get<std::string>();
    const bool is_empty = command.empty();
    if (is_empty) {
        return ToolResult{false, "Command must not be empty"};
    }

    // Ghi lệnh ra file để không phải xử lý dấu nháy của cmd.exe
    const std::string script_name = ".exec_command.sh";
    std::ofstream script(script_name, std::ios::binary);
    script << command << "\n";
    script.close();
    const bool write_failed = script.fail();
    if (write_failed) {
        return ToolResult{false, "Cannot write the command script"};
    }

    const std::string shell_command = std::format(
        "{} -c \"export PATH=/usr/bin:$PATH; timeout -k 2 {} bash {} 2>&1 </dev/null\"",
        shell, timeout_seconds, script_name);
    FILE* pipe = open_pipe(shell_command);
    const bool open_failed = pipe == nullptr;
    if (open_failed) {
        std::filesystem::remove(script_name);
        return ToolResult{false, "Cannot start the shell"};
    }

    const std::size_t output_limit = 20000;
    std::string output;
    bool truncated = false;
    std::array<char, 4096> buffer{};
    std::size_t count = std::fread(buffer.data(), 1, buffer.size(), pipe);
    while (count > 0) {
        const bool has_room = output.size() < output_limit;
        if (has_room) {
            output.append(buffer.data(), count);
        } else {
            truncated = true;
        }
        count = std::fread(buffer.data(), 1, buffer.size(), pipe);
    }
    const int exit_code = close_pipe(pipe);
    std::filesystem::remove(script_name);

    const bool is_too_long = output.size() > output_limit;
    if (is_too_long) {
        output.resize(output_limit);
        truncated = true;
    }
    std::string result = to_valid_utf8(output);
    if (truncated) {
        result += "\n[output truncated]";
    }

    // timeout trả về 124, hoặc 137 nếu phải ép dừng
    const bool timed_out = exit_code == 124 || exit_code == 137;
    if (timed_out) {
        return ToolResult{false, std::format("Command timed out after {} seconds\n{}", timeout_seconds, result)};
    }
    const bool succeeded = exit_code == 0;
    if (!succeeded) {
        return ToolResult{false, std::format("Exit code {}\n{}", exit_code, result)};
    }
    return ToolResult{true, result.empty() ? "(no output)" : result};
}
