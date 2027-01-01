#pragma once
#include "core/evaluator.h"

#include <memory>

class RequiredToolsEvaluator : public Evaluator {
public:
    explicit RequiredToolsEvaluator(std::unique_ptr<Evaluator> inner);

    EvalResult evaluate(const Task& task, const AgentResult& result) const override;

private:
    std::unique_ptr<Evaluator> inner;
};
