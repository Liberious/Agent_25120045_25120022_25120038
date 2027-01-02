#pragma once
#include "core/tool.h"

// Chạy lệnh bằng bash, giới hạn thời gian bằng lệnh timeout của coreutils
class ExecTool : public Tool {
public:
    explicit ExecTool(int timeout_seconds = 30);

    std::string name() const override;
    std::string description() const override;
    nlohmann::json parameters() const override;
    ToolResult execute(const nlohmann::json& arguments) override;

private:
    int timeout_seconds;
};
