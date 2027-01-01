#pragma once
#include "core/llm_client.h"
#include <string>
#include <map>

struct OllamaConfig {
    std::string base_url;
    std::string api_key;
    std::string model;
    double temperature = 0.2;
    int max_tokens = 1024;
};

class OllamaClient : public LLMClient {
public:
    explicit OllamaClient(OllamaConfig config);
    LLMResponse chat(const std::vector<Message>& messages,
                     const std::vector<ToolSpec>& tools) override;
private:
    std::string post(const std::string& body) const;
    OllamaConfig config_;
    std::map<std::string, nlohmann::json> extras_;  // dữ liệu kèm theo từng tool call
};