#include "ftm/launch_options.hpp"

extern const std::unordered_map <std::string, std::function <void(std::vector <std::string>)>> launch_option_functions = {
	{"--generate-players", [](const std::vector <std::string>) {
		GENERATE_PLAYERS = true;
	}},
};
