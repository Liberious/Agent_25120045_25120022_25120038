#include "harness/trajectory.h"

#include <exception>
#include <iostream>

int main() {
    try {
        Step step;
        step.thought = "Need to compute 15 * 17";
        step.action = ToolCall{"call_1", "calculator", {{"expression", "15*17"}}};
        step.tool_result = "255";
        step.tokens_used = 312;
        step.latency_ms = 890;

        Trajectory trajectory("task_001", "qwen4-35b-a3b-balanced");
        trajectory.add_step(step);
        trajectory.set_success(true);

        std::cout << trajectory.save("trajectories").string() << '\n';
        std::cout << trajectory.to_json().dump(2) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
