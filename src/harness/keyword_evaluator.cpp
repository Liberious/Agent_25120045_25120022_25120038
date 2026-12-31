#include "harness/keyword_evaluator.h"
#include "harness/text_utils.h"

EvalResult KeywordEvaluator::evaluate(const Task& task, const AgentResult& result) const {
    EvalResult evaluation;
    const std::vector<std::string> keywords = split_keywords(task.eval_script);
    const bool has_keywords = !keywords.empty();
    if (!has_keywords) {
        evaluation.reason = "No keywords in eval_script";
        return evaluation;
    }

    const std::string answer = to_lower(result.final_answer);
    int found_count = 0;
    std::string missing;
    for (const std::string& keyword : keywords) {
        const bool found = answer.find(keyword) != std::string::npos;
        if (found) {
            ++found_count;
        } else {
            missing += " " + keyword;
        }
    }

    const int total = static_cast<int>(keywords.size());
    evaluation.passed = found_count == total;
    evaluation.score = static_cast<double>(found_count) / total;
    evaluation.reason = evaluation.passed ? "All keywords found" : "Missing:" + missing;
    return evaluation;
}
