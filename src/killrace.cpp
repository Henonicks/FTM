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


#include "ftm/killrace.hpp"

#include "ftm/ftm.hpp"
#include "ftm/launch_options.hpp"

#include "henifig/henifig.hpp"

#include <fstream>


struct player_stats_t {
	time_t began;
	int place, kills, assists, points;
};

std::map <std::string, std::vector <player_stats_t>> player_stats;

constexpr void append_class(std::string& s, const std::string_view class_name) {
	if (!s.empty()) {
		s += ' ';
	}
	s += class_name;
}

int get_points(const std::string& player) {
	int res{};
	for (int i = 0; i < std::min <int>(3, player_stats[player].size()); i++) {
		res += player_stats[player][i].points;
	}
	return res;
}

bool convert_killrace(const nlohmann::json& json) {
	henifig::config_t spec;
	try {
		spec.open("../resources/specs/killrace.hfg");
	}
	catch (const henifig::parse_exception& e) {
		std::cerr << "Failed to open the spec! what(): " << e.what() << '\n';
		return false;
	}
	// not yet needed due to the hardcoded nature. sorry btw
	// const auto& stat_list = spec["STAT LIST"].get <henifig::value_array>();
	// const auto& stat_translations = spec["STAT TRANSLATIONS"].get <henifig::value_map>();
	// const auto& used_stats = spec["USED STATS"].get <henifig::value_array>();
	const auto& element_classes = spec["ELEMENT CLASSES"].get <henifig::value_map>();
	const auto& stat_worth = spec["STAT WORTH"].get <henifig::value_map>();
	std::ofstream html;
	html.open(OUTPUT_FILE.data(), std::ios::binary);
	if (!html.is_open()) {
		std::cerr << "Failed to open the file for writing!";
		return false;
	}
	html << "<!DOCTYPE html>" << '\n';
	html << R"(<html lang="en">)" << '\n';
	html << "<head>" << '\n';
	html << indent() << R"(<meta charset="UTF-8">)" << '\n';
	html << indent() << R"(<meta name="viewport" content="width=device-width" initial-scale="1.0">)" << '\n';
	html << indent() << std::format("<title>FUNament №{} leaderboard</title>", funament_number) << '\n'; // TODO: timestamp footer
	html << indent() << R"(<link rel="icon" href="../generic/leaderboard/assets/generic/tab_icon.png">)" << '\n';
	html << indent() << R"(<link rel="stylesheet" type="text/css" href="../generic/leaderboard/style.css">)" << '\n';
	html << indent() << R"(<meta name="color-scheme" content="dark">)" << '\n'; // The background and content are dark enough to where I think any dark theme extensions are unnecessary

	html << std::format(R"(<body style="background-image: url('../generic/leaderboard/assets/{}/background.png');">)", get_seasonal_type()) << '\n';
	html << indent() << std::format(R"(<table class="leaderboard {}" style="margin: 0 auto;">)", get_seasonal_type()) << '\n';
	html << indent(2) << "<thead>" << '\n';
	html << indent(3) << "<tr>" << '\n';
	html << indent(4) << std::format(R"(<th colspan="42">FUNament №{}: Killrace </th>)", funament_number) << '\n';
	html << indent(3) << "</tr>" << '\n';
	html << indent(3) << "<tr>" << '\n';
	html << indent(4) << R"(<th><img class="leaderboard-icon" src="../generic/leaderboard/assets/generic/standing_icon.png" alt="Standing" title="Player standing"></th>)" << '\n';
	html << indent(4) << std::format(R"(<th><img class="leaderboard-icon" src="../generic/leaderboard/assets/{}/player_name_icon.png" alt="" title="In-game username">Player name</th>)", get_seasonal_type()) << '\n';
	html << indent(4) << std::format(R"(<th colspan="3" class="multistat"><img class="leaderboard-icon" src="../generic/leaderboard/assets/{}/placements_icon.png" alt="" title="Per-match placements">Placements</th>)", get_seasonal_type()) << '\n';
	html << indent(4) << std::format(R"(<th colspan="4" class="multistat"><img class="leaderboard-icon" src="../generic/leaderboard/assets/{}/kills_icon.png" alt="" title="Eliminations">Kills</th>)", get_seasonal_type()) << '\n';
	html << indent(4) << std::format(R"(<th colspan="4" class="multistat"><img class="leaderboard-icon" src="../generic/leaderboard/assets/{}/assists_icon.png" alt="" title="Assists">Assists</th>)", get_seasonal_type()) << '\n';
	html << indent(4) << R"(<th colspan="4" class="multistat"><img class="leaderboard-icon" src="../generic/leaderboard/assets/generic/points_icon.png" alt="" title="Points">Points</th>)" << '\n';
	html << indent(3) << "</tr>" << '\n';
	html << indent(2) << "</thead>" << '\n';
	html << indent(2) << "<tbody>" << '\n';
	for (const nlohmann::json& x : json) {
		if (!trim_off_quotes(x["note"].get <std::string>()).empty()) {
			continue;
		}
		std::string name = x["player"];
		name = trim_off_quotes(name);
		player_stats[name].push_back({
			.began = x["began_unix"],
			.place = x["place"],
			.kills = x["kills"],
			.assists = x["assists"],
			.points =
				                                          // I ought to update the library at some point
				static_cast <int>(stat_worth.at("place").get <henifig::value_array>()[
					std::min(x["place"].get <size_t>(), stat_worth.at("place").get <henifig::value_array>().size()) - 1]) +
				static_cast <int>(stat_worth.at("kills")) * x["kills"].get <int>() +
				static_cast <int>(stat_worth.at("assists")) * x["assists"].get <int>(),
		});
	}
	for (auto& x : player_stats | std::views::values) {
		std::ranges::sort(x, [](const player_stats_t& s1, const player_stats_t& s2) {
			return s1.points > s2.points;
		});
	}
	std::ranges::sort(players, [](const std::string& p1, const std::string& p2) {
		const int points1 = get_points(p1);
		const int points2 = get_points(p2);
		if (points1 == points2) {
			const int size1 = player_stats[p1].size();
			const int size2 = player_stats[p2].size();
			if (size1 == size2) {
				return p1 < p2;
			}
			return size1 > size2;
		}
		return points1 > points2;
	});
	for (auto& x : player_stats | std::views::values) {
		x.resize(std::min <size_t>(x.size(), 3));
	}
	for (auto& x : player_stats | std::views::values) {
		std::ranges::sort(x, [](const player_stats_t& s1, const player_stats_t& s2) {
			return s1.began < s2.began;
		});
	}

	for (int i = 0; i < players.size(); i++) {
		const std::string& player_name = players[i];
		const int matches = player_stats[player_name].size();

		std::string stat_name;
		std::string class_name;
		std::string stat_value;
		int max_stat;
		int stat_sum;

		html << indent(3) << "<tr>" << '\n';

		stat_name = "standing";
		html << indent(4) << "<td";
		class_name = element_classes.at(stat_name).get <std::string>();
		if (!class_name.empty()) {
			html << std::format(R"( class="{}")", class_name);
		}
		html << ">";
		html << i + 1 << "</td>" << '\n';
		html << '\n';

		stat_name = "player";
		html << indent(4) << "<td";
		class_name = element_classes.at(stat_name).get <std::string>();
		if (!class_name.empty()) {
			html << std::format(R"( class="{}")", class_name);
		}
		html << ">";
		html << players[i] << "</td>" << '\n';
		html << '\n';

		stat_name = "place";
		max_stat = 0;
		for (int j = 0; j < matches; j++) {
			if (player_stats[player_name][max_stat].place > player_stats[player_name][j].place) {
				max_stat = j;
			}
		}
		for (int j = 0; j < 3; j++) {
			stat_value = "";
			html << indent(4) << "<td";
			class_name = element_classes.at(stat_name).get <std::string>();
			if ((class_name.starts_with("multistat ") || class_name == "multistat") && j != 0) {
				int to_erase = std::string_view("multistat").size();
				if (to_erase < class_name.size()) {
					++to_erase;
				}
				class_name.erase(0, to_erase);
			}
			if (j < matches) {
				if (player_stats[player_name][j].place == player_stats[player_name][max_stat].place) {
					append_class(class_name, "stat-highest");
				}
				stat_value = std::to_string(player_stats[player_name][j].place);
			}
			else {
				append_class(class_name, "na");
			}
			if (!class_name.empty()) {
				html << std::format(R"( class="{}")", class_name);
			}
			html << ">\n";
			html << indent(5);
			if (!stat_value.empty()) {
				html << stat_value << '\n';
				html << indent(5);
				html << std::format(R"(<footer style="font-size: 8px">+{})",
					static_cast <int>(stat_worth.at("place").get <henifig::value_array>()[
						std::min <size_t>(player_stats[player_name][j].place, stat_worth.at("place").get <henifig::value_array>().size()) - 1])
				) << "</footer>\n";
			}
			else {
				html << '-';
			}
			html << indent(4);
			html << "</td>" << '\n';
		}
		html << '\n';

		stat_name = "kills";
		max_stat = 0;
		stat_sum = 0;
		for (int j = 0; j < matches; j++) {
			stat_sum += player_stats[player_name][j].kills;
			if (player_stats[player_name][max_stat].kills < player_stats[player_name][j].kills) {
				max_stat = j;
			}
		}
		for (int j = 0; j < 3; j++) {
			stat_value = "";
			html << indent(4) << "<td";
			class_name = element_classes.at(stat_name).get <std::string>();
			if ((class_name.starts_with("multistat ") || class_name == "multistat") && j != 0) {
				int to_erase = std::string_view("multistat").size();
				if (to_erase < class_name.size()) {
					++to_erase;
				}
				class_name.erase(0, to_erase);
			}
			if (j < matches) {
				if (player_stats[player_name][j].kills == player_stats[player_name][max_stat].kills) {
					append_class(class_name, "stat-highest");
				}
				stat_value = std::to_string(player_stats[player_name][j].kills);
			}
			else {
				append_class(class_name, "na");
			}
			if (!class_name.empty()) {
				html << std::format(R"( class="{}")", class_name);
			}
			html << ">\n";
			html << indent(5);
			if (!stat_value.empty()) {
				html << stat_value << '\n';
				html << indent(5);
				html << std::format(R"(<footer style="font-size: 8px">+{})",
					static_cast <int>(stat_worth.at("kills")) * player_stats[player_name][j].kills
				) << "</footer>\n";
			}
			else {
				html << '-';
			}
			html << indent(4);
			html << "</td>" << '\n';
		}
		html << '\n';
		html << indent(4) << std::format(R"(<td class="multistat-total">{}</td>)", stat_sum) << '\n';

		stat_name = "assists";
		max_stat = 0;
		stat_sum = 0;
		for (int j = 0; j < matches; j++) {
			stat_sum += player_stats[player_name][j].assists;
			if (player_stats[player_name][max_stat].assists < player_stats[player_name][j].assists) {
				max_stat = j;
			}
		}
		for (int j = 0; j < 3; j++) {
			stat_value = "";
			html << indent(4) << "<td";
			class_name = element_classes.at(stat_name).get <std::string>();
			if ((class_name.starts_with("multistat ") || class_name == "multistat") && j != 0) {
				int to_erase = std::string_view("multistat").size();
				if (to_erase < class_name.size()) {
					++to_erase;
				}
				class_name.erase(0, to_erase);
			}
			if (j < matches) {
				if (player_stats[player_name][j].assists == player_stats[player_name][max_stat].assists) {
					append_class(class_name, "stat-highest");
				}
				stat_value = std::to_string(player_stats[player_name][j].assists);
			}
			else {
				append_class(class_name, "na");
			}
			if (!class_name.empty()) {
				html << std::format(R"( class="{}")", class_name);
			}
			html << ">\n";
			html << indent(5);
			if (!stat_value.empty()) {
				html << stat_value << '\n';
				html << indent(5);
				html << std::format(R"(<footer style="font-size: 8px">+{})",
					static_cast <int>(stat_worth.at("assists")) * player_stats[player_name][j].assists
				) << "</footer>\n";
			}
			else {
				html << '-';
			}
			html << indent(4);
			html << "</td>" << '\n';
		}
		html << '\n';
		html << indent(4) << std::format(R"(<td class="multistat-total">{}</td>)", stat_sum) << '\n';

		stat_name = "points";
		max_stat = 0;
		stat_sum = 0;
		for (int j = 0; j < matches; j++) {
			stat_sum += player_stats[player_name][j].points;
			if (player_stats[player_name][max_stat].points < player_stats[player_name][j].points) {
				max_stat = j;
			}
		}
		for (int j = 0; j < 3; j++) {
			stat_value = "";
			html << indent(4) << "<td";
			class_name = element_classes.at(stat_name).get <std::string>();
			if ((class_name.starts_with("multistat ") || class_name == "multistat") && j != 0) {
				int to_erase = std::string_view("multistat").size();
				if (to_erase < class_name.size()) {
					++to_erase;
				}
				class_name.erase(0, to_erase);
			}
			if (j < matches) {
				if (player_stats[player_name][j].points == player_stats[player_name][max_stat].points) {
					append_class(class_name, "stat-highest");
				}
				stat_value = std::to_string(player_stats[player_name][j].points);
			}
			else {
				stat_value = "-";
				append_class(class_name, "na");
			}
			if (!class_name.empty()) {
				html << std::format(R"( class="{}")", class_name);
			}
			html << ">";
			html << stat_value << "</td>" << '\n';
		}
		html << indent(4) << std::format(R"(<td class="multistat-total">{}</td>)", stat_sum) << '\n';

		html << indent(3) << "</tr>" << '\n';
	}
	html << indent(2) << "</tbody>" << '\n';
	html << indent() << "</table>" << '\n';
	html << indent() << R"(<footer style="text-align: center; font-size: 16px;">Built with &#128151; and a little bit of <a href="../../FTM">FUNament Table Maker</a>.</p></footer>)" << '\n';
	html << "</body>" << '\n';
	html << "</html>" << '\n';
	return true;
}
