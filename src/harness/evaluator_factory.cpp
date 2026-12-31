#include "harness/evaluator_factory.h"
#include "harness/functional_evaluator.h"
#include "harness/keyword_evaluator.h"

#include <stdexcept>

std::unique_ptr<Evaluator> make_evaluator(const std::string& eval_type) {
    const bool is_keyword = eval_type == "keyword";
    if (is_keyword) {
        return std::make_unique<KeywordEvaluator>();
    }
    const bool is_functional = eval_type == "functional";
    if (is_functional) {
        return std::make_unique<FunctionalEvaluator>();
    }
    throw std::invalid_argument("Unknown eval_type: " + eval_type);
}
