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

inline int funament_number; // the funament number will have to be picked by the person reading the code for now

inline std::vector <std::string> players; // the only players to put on the leaderboard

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

std::string_view get_seasonal_type();
