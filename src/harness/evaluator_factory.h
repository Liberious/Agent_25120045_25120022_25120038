#pragma once
#include "core/evaluator.h"
#include "core/llm_client.h"

#include <memory>

std::unique_ptr<Evaluator> make_evaluator(const std::string& eval_type, LLMClient* judge = nullptr);
