#pragma once

#include <string>
#include <unordered_map>
#include <functional>

void pass_options(int argc_arg, const char* argv_arg[]);

int curr_opt();
int adv_opt();

void exec(std::string_view cmd);

extern const std::unordered_map <std::string_view, std::function <void()>> launch_option_functions;

inline bool GENERATE_PLAYERS, JOLLY;
inline std::string_view INPUT_FILE = "../receptacle/matches.csv", PLAYER_FILE = "../receptacle/players.txt", OUTPUT_FILE = "standings.html", SCRIM_TYPE = "killrace", SPEC_FILE = "../resources/specs/killrace.hfg";
