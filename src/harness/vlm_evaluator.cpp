#include "harness/vlm_evaluator.h"
#include "harness/text_utils.h"

#include <expected>
#include <fstream>
#include <iterator>

namespace {

struct Criteria {
    std::string image_file;
    std::string text;
};

struct Verdict {
    double score = 0.0;
    std::string reason;
};

Criteria parse_criteria(const std::string& script) {
    Criteria criteria;
    const std::string prefix = "image:";
    const bool has_image = script.starts_with(prefix);
    if (!has_image) {
        criteria.text = trim(script);
        return criteria;
    }

    const std::string::size_type line_end = script.find('\n');
    const bool has_text = line_end != std::string::npos;
    if (has_text) {
        criteria.image_file = trim(script.substr(prefix.length(), line_end - prefix.length()));
        criteria.text = trim(script.substr(line_end + 1));
    } else {
        criteria.image_file = trim(script.substr(prefix.length()));
    }
    return criteria;
}

std::string to_base64(const std::string& data) {
    const std::string table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string encoded;
    unsigned int buffer = 0;
    int bit_count = 0;
    for (const char character : data) {
        buffer = (buffer << 8) | static_cast<unsigned char>(character);
        bit_count += 8;
        while (bit_count >= 6) {
            bit_count -= 6;
            encoded += table[(buffer >> bit_count) & 63];
        }
    }
    const bool has_rest = bit_count > 0;
    if (has_rest) {
        encoded += table[(buffer << (6 - bit_count)) & 63];
    }
    while (encoded.length() % 4 != 0) {
        encoded += '=';
    }
    return encoded;
}

std::expected<std::string, std::string> read_image(const std::string& file) {
    std::ifstream input(file, std::ios::binary);
    const bool is_open = input.is_open();
    if (!is_open) {
        return std::unexpected("Cannot open image: " + file);
    }
    const std::string data{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    const bool is_empty = data.empty();
    if (is_empty) {
        return std::unexpected("Empty image: " + file);
    }
    return to_base64(data);
}

std::expected<Verdict, std::string> parse_verdict(const std::string& reply) {
    std::string text = reply;
    const std::string think_end = "</think>";
    const std::string::size_type thought = text.rfind(think_end);
    const bool has_thought = thought != std::string::npos;
    if (has_thought) {
        text.erase(0, thought + think_end.length());
    }

    const std::string::size_type first = text.find('{');
    const std::string::size_type last = text.rfind('}');
    const bool has_object = first != std::string::npos && last != std::string::npos && first < last;
    if (!has_object) {
        return std::unexpected("Judge reply has no JSON object");
    }

    const nlohmann::json object = nlohmann::json::parse(text.substr(first, last - first + 1), nullptr, false);
    const bool has_score = object.is_object() && object.contains("score") && object["score"].is_number();
    if (!has_score) {
        return std::unexpected("Judge reply has no numeric score");
    }

    Verdict verdict;
    verdict.score = object["score"].get<double>();
    const bool in_range = verdict.score >= 0.0 && verdict.score <= 1.0;
    if (!in_range) {
        return std::unexpected("Judge score is outside 0..1");
    }
    const bool has_reason = object.contains("reason") && object["reason"].is_string();
    if (has_reason) {
        verdict.reason = object["reason"].get<std::string>();
    }
    return verdict;
}

}

VLMEvaluator::VLMEvaluator(LLMClient& judge, double threshold)
    : judge(judge), threshold(threshold) {
}

EvalResult VLMEvaluator::evaluate(const Task& task, const AgentResult& result) const {
    EvalResult evaluation;
    const Criteria criteria = parse_criteria(task.eval_script);
    const bool has_criteria = !criteria.text.empty();
    if (!has_criteria) {
        evaluation.reason = "No criteria in eval_script";
        return evaluation;
    }

    Message instructions;
    instructions.role = "system";
    instructions.content = "You grade the result of an AI agent. Reply with only a JSON object: "
                           "{\"score\": <number from 0 to 1>, \"reason\": \"<short reason>\"}.";

    Message question;
    question.role = "user";
    question.content = "Task: " + task.instruction + "\nCriteria: " + criteria.text
                       + "\nAgent answer: " + result.final_answer;

    const bool needs_image = !criteria.image_file.empty();
    if (needs_image) {
        const std::expected<std::string, std::string> image = read_image(criteria.image_file);
        const bool image_loaded = image.has_value();
        if (!image_loaded) {
            evaluation.reason = image.error();
            return evaluation;
        }
        question.images.push_back(*image);
    }

    const LLMResponse response = judge.chat({instructions, question}, {});
    const std::expected<Verdict, std::string> verdict = parse_verdict(response.content);
    const bool is_valid = verdict.has_value();
    if (!is_valid) {
        evaluation.reason = verdict.error();
        return evaluation;
    }

    evaluation.score = verdict->score;
    evaluation.passed = verdict->score >= threshold;
    evaluation.reason = verdict->reason;
    return evaluation;
}
