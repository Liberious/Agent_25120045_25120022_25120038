#include "agent/agent_loop.h"
#include "agent/basic_tools.h"
#include "client/ollama_client.h"
#include "tools/default_tools.h"
#include "tools/tool_registry.h"
#include <cstdlib>
#include <iostream>
#include <memory>

static std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: agent \"task\"\n";
        return 1;
    }
    try {
        OllamaConfig config{env("LLM_BASE_URL"), env("LLM_API_KEY"), env("LLM_MODEL")};
        if (const auto t = env("LLM_TEMPERATURE"); !t.empty()) config.temperature = std::stod(t);
        if (const auto n = env("LLM_MAX_TOKENS"); !n.empty()) config.max_tokens = std::stoi(n);
        OllamaClient client(config);

        ToolRegistry registry;
        register_default_tools(registry);
        registry.add(std::make_unique<CalculatorTool>());
        registry.add(std::make_unique<GetTimeTool>());

        AgentLoop agent(client, registry);
        agent.set_step_hook([](const Step& s) {
            if (s.action)
                std::cout << "[tool] " << s.action->name << " -> " << s.tool_result << '\n';
        });

        const auto result = agent.run("You are a helpful agent. Use tools when needed.", argv[1], 10);
        if (result.loop_detected) std::cout << "Stopped: loop detected\n";
        else if (result.hit_max_steps) std::cout << "Stopped: max steps reached\n";
        else std::cout << result.final_answer << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}