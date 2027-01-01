#include "harness/evaluator_factory.h"
#include "harness/functional_evaluator.h"
#include "harness/keyword_evaluator.h"
#include "harness/required_tools_evaluator.h"
#include "harness/vlm_evaluator.h"

#include <stdexcept>

namespace {

std::unique_ptr<Evaluator> make_base_evaluator(const std::string& eval_type, LLMClient* judge) {
    const bool is_keyword = eval_type == "keyword";
    if (is_keyword) {
        return std::make_unique<KeywordEvaluator>();
    }
    const bool is_functional = eval_type == "functional";
    if (is_functional) {
        return std::make_unique<FunctionalEvaluator>();
    }
    const bool is_vlm = eval_type == "vlm";
    if (is_vlm) {
        const bool has_judge = judge != nullptr;
        if (!has_judge) {
            throw std::invalid_argument("eval_type vlm needs an LLMClient");
        }
        return std::make_unique<VLMEvaluator>(*judge);
    }
    throw std::invalid_argument("Unknown eval_type: " + eval_type);
}

}

std::unique_ptr<Evaluator> make_evaluator(const std::string& eval_type, LLMClient* judge) {
    return std::make_unique<RequiredToolsEvaluator>(make_base_evaluator(eval_type, judge));
}
