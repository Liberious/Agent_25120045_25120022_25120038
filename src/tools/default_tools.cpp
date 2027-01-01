#include "tools/default_tools.h"
#include "harness/system_info_tool.h"
#include "tools/file_tools.h"

#include <memory>

void register_default_tools(ToolRegistry& registry) {
    registry.add(std::make_unique<ReadFileTool>());
    registry.add(std::make_unique<WriteFileTool>());
    registry.add(std::make_unique<ListDirectoryTool>());
    registry.add(std::make_unique<SystemInfoTool>());
}
