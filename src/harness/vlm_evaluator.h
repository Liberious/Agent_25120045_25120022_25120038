#pragma once
#include "core/evaluator.h"
#include "core/llm_client.h"

class VLMEvaluator : public Evaluator {
public:
    explicit VLMEvaluator(LLMClient& judge, double threshold = 0.7);

    EvalResult evaluate(const Task& task, const AgentResult& result) const override;

private:
    LLMClient& judge;
    double threshold;
};
