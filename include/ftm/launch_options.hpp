#pragma once

#include <string>
#include <unordered_map>
#include <functional>

namespace ftm {
	void pass_options(int argc_arg, const char* argv_arg[]);

	int curr_opt();
	int adv_opt();

	void exec(std::string_view cmd);

	extern const std::unordered_map <std::string_view, std::function <void()>> launch_option_functions;
}
