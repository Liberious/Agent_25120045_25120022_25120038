#pragma once
#include "core/types.h"

#include <filesystem>

std::vector<Task> load_tasks(const std::filesystem::path& file);
