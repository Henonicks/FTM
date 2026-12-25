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

inline bool GENERATE_PLAYERS, JOLLY;
inline std::string_view INPUT_FILE = "../receptacle/matches.csv",
PLAYER_FILE = "../receptacle/players.txt",
OUTPUT_FILE = "standings.html",
SCRIM_TYPE = "killrace",
SPEC_FILE = "../resources/specs/killrace_solo.hfg";
inline int MAX_MATCHES = 3;

inline int FUNAMENT_NUMBER;
inline bool FUNAMENT_NUMBER_SET;
inline std::string FUNAMENT_DATE = "&lt;no date assigned&gt;", FUNAMENT_TIME = "&lt;no time assigned&gt;";
inline bool FUNAMENT_DATE_TIME_SET;
inline std::string FUNAMENT_DATE_TIME;
inline bool AUTOCONFIRM;

inline std::vector <std::string> players; // the only players to put on the leaderboard
inline std::unordered_map <std::string, int> fair_placements; // if someone has the same amount of points as someone else,
                                          // a fair way to place them is to put them on the same place as the other player
inline std::map <int, int> places;

enum class scrim_types {
	killrace,
};

bool confirm();

bool convert(const nlohmann::json& json, scrim_types scrim_type);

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

std::string_view get_seasonal_type();
