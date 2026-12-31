#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <print>

int main() {
    nlohmann::json info;
    info["curl"] = curl_version();
    info["sqlite"] = sqlite3_libversion();
    std::println("{}", info.dump(2));
    return 0;
}
