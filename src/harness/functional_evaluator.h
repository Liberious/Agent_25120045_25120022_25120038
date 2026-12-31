#pragma once
#include "core/evaluator.h"

class FunctionalEvaluator : public Evaluator {
public:
    explicit FunctionalEvaluator(const std::string& shell = "C:\\msys64\\usr\\bin\\bash.exe");

    EvalResult evaluate(const Task& task, const AgentResult& result) const override;

private:
    std::string shell;
};
