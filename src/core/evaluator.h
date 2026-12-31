#pragma once
#include "core/types.h"

class Evaluator {
public:
    virtual ~Evaluator() = default;
    virtual EvalResult evaluate(const Task& task, const AgentResult& result) const = 0;
};
