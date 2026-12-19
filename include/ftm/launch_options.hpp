#pragma once

#include <string>
#include <unordered_map>
#include <functional>

extern const std::unordered_map <std::string, std::function <void(std::vector <std::string>)>> launch_option_functions;

inline bool GENERATE_PLAYERS;
