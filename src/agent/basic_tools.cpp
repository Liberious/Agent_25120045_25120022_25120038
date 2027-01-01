#include "agent/basic_tools.h"
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <expected>
#include <format>
#include <iomanip>
#include <sstream>

namespace {
using Value = std::expected<double, std::string>;

// sum = product (+|- product)*, product = factor (*|/ factor)*
class Parser {
public:
    explicit Parser(std::string text) : text_(std::move(text)) {}
    Value parse() {
        Value v = sum();
        if (v && peek() != '\0') return std::unexpected("Unexpected character");
        return v;
    }

private:
    char peek() {
        while (std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
        return text_[pos_];
    }
    Value sum() {
        Value v = product();
        while (v && (peek() == '+' || peek() == '-')) {
            const char op = text_[pos_++];
            const Value r = product();
            if (!r) return r;
            v = op == '+' ? *v + *r : *v - *r;
        }
        return v;
    }
    Value product() {
        Value v = factor();
        while (v && (peek() == '*' || peek() == '/')) {
            const char op = text_[pos_++];
            const Value r = factor();
            if (!r) return r;
            if (op == '/' && *r == 0) return std::unexpected("Division by zero");
            v = op == '*' ? *v * *r : *v / *r;
        }
        return v;
    }
    Value factor() {
        const char c = peek();
        if (c == '-') {
            ++pos_;
            const Value v = factor();
            if (!v) return v;
            return -*v;
        }
        if (c == '(') {
            ++pos_;
            const Value v = sum();
            if (!v) return v;
            if (peek() != ')') return std::unexpected("Missing )");
            ++pos_;
            return v;
        }
        if (!std::isdigit(static_cast<unsigned char>(c)) && c != '.')
            return std::unexpected("Number expected");
        const char* begin = text_.c_str() + pos_;
        char* end = nullptr;
        const double number = std::strtod(begin, &end);
        if (end == begin) return std::unexpected("Invalid number");
        pos_ += end - begin;
        return number;
    }
    std::string text_;
    std::size_t pos_ = 0;
};
}  // namespace

ToolResult CalculatorTool::execute(const nlohmann::json& arguments) {
    const std::string text = arguments.value("expression", "");
    if (text.size() > 200) return {false, "Expression too long"};
    const Value v = Parser(text).parse();
    if (!v) return {false, v.error()};
    return {true, std::format("{}", *v)};
}

ToolResult GetTimeTool::execute(const nlohmann::json&) {
    const std::time_t now = std::time(nullptr);
    std::ostringstream out;
    out << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S");
    return {true, out.str()};
}