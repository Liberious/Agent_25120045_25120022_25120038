#include "tools/web_search_tool.h"

#include <curl/curl.h>

#include <cstdlib>
#include <format>
#include <memory>
#include <stdexcept>

namespace {

const std::size_t result_limit = 5;

std::size_t append(char* data, std::size_t size, std::size_t count, void* target) {
    static_cast<std::string*>(target)->append(data, size * count);
    return size * count;
}

using Curl = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

std::string escape(CURL* curl, const std::string& text) {
    const std::unique_ptr<char, decltype(&curl_free)> escaped(
        curl_easy_escape(curl, text.c_str(), static_cast<int>(text.size())), &curl_free);
    const bool failed = escaped == nullptr;
    if (failed) {
        throw std::runtime_error("Cannot encode the query");
    }
    return escaped.get();
}

std::string download(CURL* curl, const std::string& url) {
    std::string body;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "cpp-agent/1.0");

    const CURLcode code = curl_easy_perform(curl);
    const bool request_failed = code != CURLE_OK;
    if (request_failed) {
        throw std::runtime_error(curl_easy_strerror(code));
    }
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    const bool bad_status = status != 200;
    if (bad_status) {
        throw std::runtime_error(std::format("HTTP status {}", status));
    }
    return body;
}

std::string text_of(const nlohmann::json& object, const std::string& key) {
    const bool has_text = object.contains(key) && object.at(key).is_string();
    return has_text ? object.at(key).get<std::string>() : "";
}

}

std::string WebSearchTool::format_duckduckgo(const nlohmann::json& response) {
    std::string output;
    const std::string answer = text_of(response, "Answer");
    if (!answer.empty()) {
        output += std::format("{}\n", answer);
    }
    const std::string summary = text_of(response, "AbstractText");
    if (!summary.empty()) {
        output += std::format("{} ({})\n", summary, text_of(response, "AbstractURL"));
    }
    std::size_t count = 0;
    for (const auto& topic : response.value("RelatedTopics", nlohmann::json::array())) {
        const std::string text = text_of(topic, "Text");
        const bool is_usable = !text.empty() && count < result_limit;
        if (is_usable) {
            output += std::format("- {} ({})\n", text, text_of(topic, "FirstURL"));
            ++count;
        }
    }
    return output;
}

std::string WebSearchTool::format_searxng(const nlohmann::json& response) {
    std::string output;
    std::size_t count = 0;
    for (const auto& item : response.value("results", nlohmann::json::array())) {
        const bool has_room = count < result_limit;
        if (has_room) {
            output += std::format("- {}: {} ({})\n", text_of(item, "title"),
                                  text_of(item, "content"), text_of(item, "url"));
            ++count;
        }
    }
    return output;
}

std::string WebSearchTool::name() const {
    return "web_search";
}

std::string WebSearchTool::description() const {
    return "Search the web and return short results with links.";
}

nlohmann::json WebSearchTool::parameters() const {
    return {{"type", "object"},
            {"properties", {{"query", {{"type", "string"}, {"description", "Search query"}}}}},
            {"required", {"query"}}};
}

ToolResult WebSearchTool::execute(const nlohmann::json& arguments) {
    const std::string query = arguments.at("query").get<std::string>();
    const bool is_empty = query.empty();
    if (is_empty) {
        return ToolResult{false, "Query must not be empty"};
    }
    const Curl curl(curl_easy_init(), &curl_easy_cleanup);
    const bool init_failed = curl == nullptr;
    if (init_failed) {
        return ToolResult{false, "Cannot start libcurl"};
    }

    const char* searxng = std::getenv("SEARXNG_URL");
    const bool use_searxng = searxng != nullptr;
    const std::string encoded = escape(curl.get(), query);
    const std::string url = use_searxng
        ? std::format("{}/search?q={}&format=json", searxng, encoded)
        : std::format("https://api.duckduckgo.com/?q={}&format=json&no_html=1&skip_disambig=1", encoded);

    // Lỗi mạng hoặc JSON ném exception, ToolRegistry sẽ bắt
    const nlohmann::json response = nlohmann::json::parse(download(curl.get(), url));
    const std::string output = use_searxng ? format_searxng(response) : format_duckduckgo(response);
    const bool found_nothing = output.empty();
    return ToolResult{true, found_nothing ? "No results" : output};
}
