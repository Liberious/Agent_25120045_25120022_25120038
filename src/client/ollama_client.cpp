#include "client/ollama_client.h"
#include <curl/curl.h>
#include <memory>
#include <stdexcept>
#include <utility>

using json = nlohmann::json;

// libcurl gọi hàm này mỗi khi nhận được một mẩu dữ liệu
static size_t append(char* data, size_t size, size_t count, void* out) {
    static_cast<std::string*>(out)->append(data, size * count);
    return size * count;
}

OllamaClient::OllamaClient(OllamaConfig config) : config_(std::move(config)) {}

std::string OllamaClient::post(const std::string& body) const {
    // unique_ptr tự giải phóng, kể cả khi có exception
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), &curl_easy_cleanup);
    if (!curl) throw std::runtime_error("Khong khoi tao duoc curl");

    curl_slist* list = curl_slist_append(nullptr, "Content-Type: application/json");
    const std::string auth = "Authorization: Bearer " + config_.api_key;
    list = curl_slist_append(list, auth.c_str());
    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(list, &curl_slist_free_all);

    const std::string url = config_.base_url + "/chat/completions";
    std::string response;
    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
    curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, 300L);

    const CURLcode code = curl_easy_perform(curl.get());
    if (code != CURLE_OK) throw std::runtime_error(curl_easy_strerror(code));

    long status = 0;
    curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &status);
    if (status >= 400) throw std::runtime_error("HTTP " + std::to_string(status) + ": " + response);
    return response;
}

LLMResponse OllamaClient::chat(const std::vector<Message>& messages,
                               const std::vector<ToolSpec>& tools) {
    json request = {{"model", config_.model},
                    {"temperature", config_.temperature},
                    {"max_tokens", config_.max_tokens},
                    {"messages", json::array()}};

    // 1. Gửi lịch sử hội thoại
    for (const auto& m : messages) {
        json content = m.content;
        if (!m.images.empty()) {  // có ảnh: content thành một mảng gồm chữ và ảnh
            content = json::array({json{{"type", "text"}, {"text", m.content}}});
            for (const auto& image : m.images) {
                const std::string type = image.starts_with("/9j/") ? "jpeg" : "png";
                const std::string url = image.starts_with("data:")
                    ? image : "data:image/" + type + ";base64," + image;
                content.push_back({{"type", "image_url"}, {"image_url", {{"url", url}}}});
            }
        }
        json item = {{"role", m.role}, {"content", content}};
            for (const auto& call : m.tool_calls) {
                json c = {{"id", call.id},
                    {"type", "function"},
                    {"function", {{"name", call.name}, {"arguments", call.arguments.dump()}}}};
                if (extras_.contains(call.id)) c["extra_content"] = extras_.at(call.id);
                item["tool_calls"].push_back(c);
            }
        if (!m.tool_call_id.empty()) item["tool_call_id"] = m.tool_call_id;
        request["messages"].push_back(item);
    }

    // 2. Cho model biết có những tool nào
    for (const auto& t : tools)
        request["tools"].push_back(
            {{"type", "function"},
             {"function",
              {{"name", t.name}, {"description", t.description}, {"parameters", t.parameters}}}});

    const json reply = json::parse(post(request.dump()), nullptr, false);
    if (!reply.is_object() || !reply.contains("choices") || !reply["choices"].is_array() ||
        reply["choices"].empty() || !reply["choices"][0].contains("message"))
        throw std::runtime_error("Malformed response from LLM server");
    const json& choice = reply["choices"][0];
    if (choice.contains("finish_reason") && choice["finish_reason"] == "length")
        throw std::runtime_error("Response cut off: increase LLM_MAX_TOKENS");   
    const json& message = reply["choices"][0]["message"];

    // 3. Đọc câu trả lời và các tool model muốn gọi
    LLMResponse result;
    if (message.contains("content") && message["content"].is_string())
        result.content = message["content"];
    if (message.contains("tool_calls") && message["tool_calls"].is_array())
        for (const auto& c : message["tool_calls"]) {
            const json& f = c.at("function");
            if (c.contains("extra_content"))
                extras_[c.value("id", "")] = c["extra_content"];
            result.tool_calls.push_back(
                {c.value("id", ""), f.value("name", ""),
                 json::parse(f.value("arguments", "{}"), nullptr, false)});
        }
    if (reply.contains("usage"))
        result.tokens_used = reply["usage"].value("total_tokens", 0);
    return result;
}