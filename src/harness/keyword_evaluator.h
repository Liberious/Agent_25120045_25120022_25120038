#pragma once
#include "core/evaluator.h"

class KeywordEvaluator : public Evaluator {
public:
    EvalResult evaluate(const Task& task, const AgentResult& result) const override;
};
