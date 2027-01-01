#include "agent/agent_loop.h"
#include "agent/basic_tools.h"
#include <cstdlib>
#include <iostream>

#define CHECK(x) \
    if (!(x)) { std::cerr << "FAIL: " #x << '\n'; std::exit(1); }

// Đòi gọi tool trong `tool_turns` lượt đầu, sau đó trả lời
class FakeClient : public LLMClient {
public:
    explicit FakeClient(int tool_turns) : left_(tool_turns) {}
    LLMResponse chat(const std::vector<Message>& messages,
                     const std::vector<ToolSpec>&) override {
        last = messages;
        if (left_-- > 0) return {"", {{"1", "calculator", {{"expression", "15*17"}}}}, 10};
        return {"255", {}, 5};
    }
    std::vector<Message> last;

private:
    int left_;
};

class FakeTools : public ToolExecutor {
public:
    std::vector<ToolSpec> specs() const override { return {}; }
    ToolResult run(const ToolCall&) override { return {true, "255"}; }
};

int main() {
    FakeTools tools;

    // 1. Gọi tool một lần rồi trả lời
    FakeClient client(1);
    AgentLoop agent(client, tools);
    int hooked = 0;
    agent.set_step_hook([&](const Step&) { ++hooked; });
    const auto result = agent.run("system", "15*17?", 5);
    CHECK(result.final_answer == "255");
    CHECK(result.steps.size() == 2);
    CHECK(hooked == 2);
    CHECK(!result.hit_max_steps);
    CHECK(client.last.back().role == "tool");

    // 2. Model đòi tool mãi thì phải dừng ở max_steps
    FakeClient endless(100);
    AgentLoop limited(endless, tools);
    const auto stopped = limited.run("system", "loop", 3);
    CHECK(stopped.hit_max_steps);
    CHECK(stopped.steps.size() == 3);

    // 3. Lặp cùng một lệnh thì dừng ở lần thứ 5
    FakeClient repeating(100);
    AgentLoop guarded(repeating, tools);
    const auto looped = guarded.run("system", "loop", 10);
    CHECK(looped.loop_detected);
    CHECK(looped.steps.size() == 5);

    // 4. Ping-pong A B A B
    LoopDetector detector;
    const ToolCall a{"1", "read", {}}, b{"2", "write", {}};
    CHECK(detector.check(a) == LoopStatus::Ok);
    CHECK(detector.check(b) == LoopStatus::Ok);
    CHECK(detector.check(a) == LoopStatus::Ok);
    CHECK(detector.check(b) == LoopStatus::Warning);
    CHECK(detector.check(a) == LoopStatus::Warning);
    CHECK(detector.check(b) == LoopStatus::Critical);

    CalculatorTool calc;
    CHECK(calc.execute({{"expression", "15*17"}}).output == "255");
    CHECK(calc.execute({{"expression", "(2+3)*-4"}}).output == "-20");
    CHECK(!calc.execute({{"expression", "1/0"}}).success);
    CHECK(!calc.execute({{"expression", "2+"}}).success);

    std::cout << "All agent tests passed\n";
}