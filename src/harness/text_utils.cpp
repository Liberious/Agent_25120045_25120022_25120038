#include "harness/text_utils.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace {

char to_lower_char(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

}

std::string to_lower(std::string text) {
    std::ranges::transform(text, text.begin(), to_lower_char);
    return text;
}

std::string trim(const std::string& text) {
    const std::string spaces = " \t\r\n";
    const std::string::size_type first = text.find_first_not_of(spaces);
    const bool is_blank = first == std::string::npos;
    if (is_blank) {
        return "";
    }
    const std::string::size_type last = text.find_last_not_of(spaces);
    return text.substr(first, last - first + 1);
}

std::vector<std::string> split_keywords(const std::string& line) {
    std::vector<std::string> keywords;
    std::istringstream stream(line);
    std::string part;
    while (std::getline(stream, part, ',')) {
        const std::string keyword = to_lower(trim(part));
        const bool has_text = !keyword.empty();
        if (has_text) {
            keywords.push_back(keyword);
        }
    }
    return keywords;
}
