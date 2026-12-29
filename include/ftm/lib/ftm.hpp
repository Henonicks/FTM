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


#pragma once

#include "nlohmann/json.hpp"

constexpr std::string_view DEFAULT_DATE = "&lt;no date assigned&gt;";
constexpr std::string_view DEFAULT_TIME = "&lt;no time assigned&gt;";

constexpr std::string make_date_time(const std::string_view date = DEFAULT_DATE, const std::string_view time = DEFAULT_TIME) {
	return std::format("{} @ {}", date, time);
}

namespace ftm {
	enum class scrim_types {
		na,
		killrace_solo,
	};

	struct options_t {
		bool generate_players{}, jolly{};
		std::string_view
		input_file = "../receptacle/matches.csv",
		player_file = "../receptacle/players.txt",
		output_file = "standings.html",
		scrim_type_str = "killrace_solo",
		spec_file = "../resources/specs/killrace_solo.hfg";
		int max_matches = 3;

		int funament_number{};
		std::string funament_date_time = make_date_time();

		[[nodiscard]] std::string_view get_seasonal_type() const;
	};

	struct meta_t {
		std::vector <std::string> players; // the only players to put on the leaderboard
		std::unordered_map <std::string, int> fair_placements; // if someone has the same amount of points as someone else,
		std::map <int, int> places;                            // a fair way to place them is to put them on the same place as the other player
	};

	inline scrim_types scrim_type_from_str(const std::string_view str) {
		if (str == "killrace_solo") {
			return scrim_types::killrace_solo;
		}
		return scrim_types::na;
	}

	inline bool FUNAMENT_NUMBER_SET;
	inline bool FUNAMENT_DATE_TIME_SET;
	inline bool AUTOCONFIRM;

	inline options_t opts;

	bool confirm();

	bool convert(const options_t& options = opts, meta_t meta = {});

	constexpr std::string indent(const size_t n = 1) {
		return std::string(n * 4, ' ');
	}

	constexpr std::string trim_off_quotes(const std::string_view s) {
		if (s.starts_with('"') && s.ends_with('"')) {
			return std::string(s.substr(1, s.size() - 2));
		}
		return std::string(s);
	}

	constexpr std::string to_lower(const std::string_view s) {
		std::string res;
		for (const char x : s) {
			res += tolower(x);
		}
		return res;
	}

	constexpr std::vector <std::string> tokenise_classes(const std::string_view s) {
		std::vector <std::string> res;
		std::string buffer;
		for (const char x : s) {
			if (x != ' ') {
				buffer += x;
			}
			else {
				res.push_back(buffer);
				buffer.clear();
			}
		}
		if (!buffer.empty()) {
			res.push_back(buffer);
		}
		return res;
	};

	bool generate_players(const options_t& options);
}

