/**************************************************************************
 * Copyright 2026 Ramskyi Roman
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at

 * http://www.apache.org/licenses/LICENSE-2.0

 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
***************************************************************************/


#include "ftm/launch_options.hpp"

#include "ftm/ftm.hpp"
#include "ftm/exception.hpp"

int argc;
const char** argv;

int opt_it = 1;

void pass_options(const int argc_arg, const char* argv_arg[]) {
	argc = argc_arg;
	argv = argv_arg;
}

int curr_opt() {
	return opt_it;
}

int adv_opt() {
	return ++opt_it;
}

void exec(const std::string_view cmd) {
	launch_option_functions.at(cmd.data())();
}

auto alias = exec;

[[nodiscard]] std::string_view read_next(const bool fatal = false) {
	if (adv_opt() < argc) {
		return argv[curr_opt()];
	}
	if (fatal) {
		throw missing_launch_option_argument_exception();
	}
	return "";
}

extern const std::unordered_map <std::string_view, std::function <void()>> launch_option_functions = {
	{"-y", [] {
		AUTOCONFIRM = true;
	}},
	{"-n", [] {
		alias("--funament-number");
	}},
	{"--funament-number", [] {
		FUNAMENT_NUMBER_SET = true;
		FUNAMENT_NUMBER = std::stoi(read_next(true).data());
	}},
	{"--generate-players", [] {
		GENERATE_PLAYERS = true;
	}},
	{"--jolly", [] {
		JOLLY = true;
	}},
	{"-i", [] {
		alias("--input");
	}},
	{"--input", [] {
		INPUT_FILE = read_next(true);
	}},
	{"-p", [] {
		alias("--player-file");
	}},
	{"--player-file", [] {
		PLAYER_FILE = read_next(true);
	}},
	{"-o", [] {
		alias("--output");
	}},
	{"--output", [] {
		OUTPUT_FILE = read_next(true);
	}},
	{"-t", [] {
		alias("--scrim-type");
	}},
	{"--scrim-type", [] {
		SCRIM_TYPE = read_next(true);
	}},
	{"-s", [] {
		alias("--spec");
	}},
	{"--spec", [] {
		SPEC_FILE = read_next(true);
	}},
	{"--max-matches", [] {
		MAX_MATCHES = std::stoi(read_next(true).data());
	}},
	{"--date-time", [] {
		FUNAMENT_DATE_TIME_SET = true;
		FUNAMENT_DATE_TIME = read_next();
	}},
};
