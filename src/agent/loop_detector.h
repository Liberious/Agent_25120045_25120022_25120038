#pragma once
#include "core/types.h"

struct LoopConfig {
    int repeat_warning = 3, repeat_critical = 5;
    int pingpong_warning = 4, pingpong_critical = 6;
};

enum class LoopStatus { Ok, Warning, Critical };

class LoopDetector {
public:
    explicit LoopDetector(LoopConfig config = {}) : config_(config) {}
    LoopStatus check(const ToolCall& call);

private:
    LoopConfig config_;
    std::vector<std::string> history_;
};