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

#include "ftm/lib/ftm.hpp"
#include "ftm/lib/exception.hpp"

int argc;
const char** argv;

int opt_it = 1;

void ftm::pass_options(const int argc_arg, const char* argv_arg[]) {
	argc = argc_arg;
	argv = argv_arg;
}

int ftm::curr_opt() {
	return opt_it;
}

int ftm::adv_opt() {
	return ++opt_it;
}

void ftm::exec(const std::string_view cmd) {
	launch_option_functions.at(cmd.data())();
}

auto alias = ftm::exec;

[[nodiscard]] std::string_view read_next(const bool fatal = false) {
	if (ftm::adv_opt() < argc) {
		return argv[ftm::curr_opt()];
	}
	if (fatal) {
		throw ftm::missing_launch_option_argument_exception();
	}
	return "";
}

extern const std::unordered_map <std::string_view, std::function <void()>> ftm::launch_option_functions = {
	{"-y", [] {
		AUTOCONFIRM = true;
	}},
	{"-n", [] {
		alias("--funament-number");
	}},
	{"--funament-number", [] {
		FUNAMENT_NUMBER_SET = true;
		opts.funament_number = std::stoi(read_next(true).data());
	}},
	{"--generate-players", [] {
		opts.generate_players = true;
	}},
	{"--jolly", [] {
		opts.jolly = true;
	}},
	{"-i", [] {
		alias("--input");
	}},
	{"--input", [] {
		opts.input_file = read_next(true);
	}},
	{"-p", [] {
		alias("--player-file");
	}},
	{"--player-file", [] {
		opts.player_file = read_next(true);
	}},
	{"-o", [] {
		alias("--output");
	}},
	{"--output", [] {
		opts.output_file = read_next(true);
	}},
	{"-t", [] {
		alias("--scrim-type");
	}},
	{"--scrim-type", [] {
		opts.scrim_type_str = read_next(true);
	}},
	{"-s", [] {
		alias("--spec");
	}},
	{"--spec", [] {
		opts.spec_file = read_next(true);
	}},
	{"--max-matches", [] {
		opts.max_matches = std::stoi(read_next(true).data());
	}},
	{"--date-time", [] {
		FUNAMENT_DATE_TIME_SET = true;
		opts.funament_date_time = read_next();
	}},
};
