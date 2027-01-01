#include "agent/loop_detector.h"

LoopStatus LoopDetector::check(const ToolCall& call) {
    history_.push_back(call.name + call.arguments.dump());
    const int n = static_cast<int>(history_.size());

    int repeat = 1;  // số lần giống nhau liên tiếp ở cuối
    while (repeat < n && history_[n - 1 - repeat] == history_[n - 1]) ++repeat;

    int pingpong = 0;  // độ dài đoạn A B A B ở cuối
    if (n >= 2 && history_[n - 1] != history_[n - 2]) {
        pingpong = 2;
        while (pingpong < n && history_[n - 1 - pingpong] == history_[n + 1 - pingpong]) ++pingpong;
    }

    if (repeat >= config_.repeat_critical || pingpong >= config_.pingpong_critical)
        return LoopStatus::Critical;
    if (repeat >= config_.repeat_warning || pingpong >= config_.pingpong_warning)
        return LoopStatus::Warning;
    return LoopStatus::Ok;
}