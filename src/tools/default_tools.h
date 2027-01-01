#pragma once
#include "tools/tool_registry.h"

// Đăng ký các tool có sẵn. Người A gọi hàm này trong main.cpp.
void register_default_tools(ToolRegistry& registry);
