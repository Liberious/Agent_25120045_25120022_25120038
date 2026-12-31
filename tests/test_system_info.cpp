#include "harness/system_info_tool.h"

#include <exception>
#include <iostream>

int main() {
    try {
        SystemInfoTool tool;
        const ToolResult result = tool.execute(nlohmann::json::object());
        std::cout << tool.name() << '\n' << tool.parameters().dump() << '\n' << result.output << '\n';

        const bool succeeded = result.success;
        if (!succeeded) {
            std::cout << "FAIL\n";
            return 1;
        }

        const nlohmann::json info = nlohmann::json::parse(result.output);
        const bool has_fields = info.contains("os") && info.contains("cpu_threads") && info.contains("current_directory") && info.contains("disk_total_mb") && info.contains("disk_free_mb");
        std::cout << (has_fields ? "PASS" : "FAIL") << '\n';
        return has_fields ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
