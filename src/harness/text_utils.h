#pragma once
#include <string>
#include <vector>

std::string to_lower(std::string text);
std::string trim(const std::string& text);
std::vector<std::string> split_keywords(const std::string& line);
