#pragma once
#include "core/tool.h"

// Mặc định dùng DuckDuckGo Instant Answer API.
// Nếu có biến môi trường SEARXNG_URL thì dùng SearXNG.
class WebSearchTool : public Tool {
public:
    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;

    // Tách riêng để test được mà không cần mạng
    static std::string format_duckduckgo(const nlohmann::json& response);
    static std::string format_searxng(const nlohmann::json& response);
};
