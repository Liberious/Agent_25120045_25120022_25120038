#pragma once
#include "core/evaluator.h"

#include <memory>

std::unique_ptr<Evaluator> make_evaluator(const std::string& eval_type);
