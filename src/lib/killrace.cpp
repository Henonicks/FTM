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


#include "ftm/lib/killrace.hpp"

#include "ftm/lib/ftm.hpp"

#include "henifig/henifig.hpp"

#include <fstream>

// TODO: rethink the options params in the functions

struct player_stats_t {
	time_t began{};
	std::map <std::string_view, int> stats;
	constexpr int& operator [](const std::string_view& stat) {
		return stats[stat];
	}
	constexpr int& points() {
		return stats["points"];
	}
};

using player_stats_map = std::map <std::string, std::vector <player_stats_t>>;

struct stat_translation_t {
	std::string_view alt, tooltip, text;
};

constexpr void append_class(std::string& s, const std::string_view class_name) {
	if (!s.empty()) {
		s += ' ';
	}
	s += class_name;
}

constexpr std::string set_class(const std::string_view class_name) {
	return !class_name.empty() ? std::format(R"( class="{}")", class_name) : "";
}

constexpr int get_total_points(const std::string& player, const ftm::options_t& options, player_stats_map& player_stats) {
	int res{};
	for (int i = 0; i < std::min <int>(options.max_matches, player_stats[player].size()); i++) {
		res += player_stats[player][i].points();
	}
	return res;
}

constexpr int get_points(const int stat_value, const henifig::value_array& stat_worth) {
	return stat_worth[std::min <int>(stat_value, stat_worth.size()) - 1];
}

constexpr int get_points(const int stat_value, const int stat_worth) {
	return stat_value * stat_worth;
}

constexpr int get_points(const int stat_value, const henifig::value_t& stat_worth) {
	switch (stat_worth.index()) {
	case henifig::array:
		return get_points(stat_value, stat_worth.get <henifig::value_array>());
	case henifig::longlong:
	case henifig::ulonglong:
		return get_points(stat_value, static_cast <int>(stat_worth));
	default: return 0;
	}
}

henifig::map_t stat_asset_types;
constexpr std::string_view get_asset_type(const std::string& s, const ftm::options_t& options) {
	const std::string& type = stat_asset_types.get().at(s);
	if (type.front() == '<' && type.back() == '>') {
		if (type == "<seasonal>") {
			return options.get_seasonal_type();
		}
		return "";
	}
	return type;
}

bool ftm::convert_killrace(const nlohmann::json& json, const options_t& options, meta_t& data) {
	player_stats_map player_stats;
	henifig::config_t spec;
	try {
		spec.open(options.spec_file); // not sure how to select the team complexion atm
	}
	catch (const henifig::parse_exception& e) {
		std::cerr << "Failed to open the spec! what(): " << e.what() << '\n';
		return false;
	}
	const auto& header_stat_list = spec["HEADER STAT LIST"].get <henifig::value_array>();
	stat_asset_types = spec["STAT ASSET TYPES"];
	const auto& stat_list = spec["STAT LIST"].get <henifig::value_array>();
	const auto& stat_translations = spec["STAT TRANSLATIONS"].get <henifig::value_map>();
	const auto translate_stat = [&stat_translations](const std::string& stat_name) {
		return stat_translation_t{
			.alt = stat_translations.at(stat_name)[static_cast <size_t>(0)], // look into std::enable_if for this in Henifig
			.tooltip = stat_translations.at(stat_name)[static_cast <size_t>(1)],
			.text = stat_translations.at(stat_name)[static_cast <size_t>(2)],
		};
	};
	const auto& element_classes = spec["ELEMENT CLASSES"].get <henifig::value_map>();
	const auto& stat_worth = spec["STAT WORTH"].get <henifig::value_map>();
	const auto less_is_more = [&stat_worth](const std::string& stat) {
		return stat != "points" && stat_worth.at(stat).is <henifig::array_t>();
	};
	const auto get_colspan = [&element_classes, less_is_more, &options](const std::string& stat) {
		if (std::ranges::contains(tokenise_classes(element_classes.at(stat)), "multistat")) {
			return options.max_matches + !less_is_more(stat);
		}
		return 1;
	};
	const auto set_colspan = [get_colspan](const std::string& stat) -> std::string {
		const int colspan = get_colspan(stat);
		if (colspan > 1) {
			return std::format(R"( colspan="{}")", colspan);
		}
		return "";
	};
	{
		const auto output_parent_path = std::filesystem::path(options.output_file).parent_path();
		if (!output_parent_path.empty()) {
			std::filesystem::create_directories(output_parent_path);
		}
	}
	std::ofstream html;
	html.open(options.output_file.data(), std::ios::binary);
	if (!html.is_open()) {
		std::cerr << "Failed to open the file for writing!" << std::endl;
		return false;
	}

	{
		html << "<!DOCTYPE html>" << '\n';
		html << R"(<html lang="en">)" << '\n';
		html << "<head>" << '\n';
		html << indent() << R"(<meta charset="UTF-8">)" << '\n';
		html << indent() << R"(<meta name="viewport" content="width=device-width, initial-scale=1.0">)" << '\n';
		html << indent() << std::format("<title>FUNament №{} leaderboard</title>", options.funament_number) << '\n';
		html << indent() << R"(<link rel="icon" href="../generic/leaderboard/assets/generic/tab_icon.png">)" << '\n';
		html << indent() << R"(<link rel="stylesheet" type="text/css" href="../generic/leaderboard/style.css">)" << '\n';
		html << indent() << R"(<meta name="color-scheme" content="dark">)" << '\n'; // The background and content are dark enough to where I think any dark theme extensions are unnecessary

		std::string table_header;
		int total_colspan{};
		for (const std::string& x : header_stat_list) {
			total_colspan += get_colspan(x);
			const stat_translation_t stat_translation = translate_stat(x);
			table_header += indent(4) + std::format(
				R"(<th{}{}><img class="leaderboard-icon" src="../generic/leaderboard/assets/{}/{}_icon.png" alt="{}" title="{}">{}</th>)",
				set_colspan(x), set_class(element_classes.at(x)), get_asset_type(x, options), x, stat_translation.alt, stat_translation.tooltip, stat_translation.text)
			+ '\n';
		}
		html << std::format(R"(<body style="background-image: url('../generic/leaderboard/assets/{}/background.png');">)", options.get_seasonal_type()) << '\n';
		html << indent() << std::format(R"(<table class="leaderboard {}" style="margin: 0 auto;">)", options.get_seasonal_type()) << '\n';
		html << indent(2) << "<thead>" << '\n';
		html << indent(3) << "<tr>" << '\n';
		html << indent(4) << std::format(R"(<th colspan="{}">)", total_colspan) << '\n';
		html << indent(5) << std::format("FUNament №{}: Killrace", options.funament_number) << '\n';
		html << indent(5) << std::format(R"(<footer style="font-size: 13px;">Started on {} UTC</footer>)", options.funament_date_time) << '\n';
		html << indent(4) << "</th>" << '\n';
		html << indent(3) << "</tr>" << '\n';
		html << indent(3) << "<tr>" << '\n';
		html << table_header;
		html << indent(3) << "</tr>" << '\n';
		html << indent(2) << "</thead>" << '\n';
	}
	html << indent(2) << "<tbody>" << '\n';
	for (const nlohmann::json& match_info : json) {
		if (!trim_off_quotes(match_info["note"].get <std::string>()).empty()) {
			continue;
		}
		std::string name = match_info["player"];
		name = trim_off_quotes(name);
		player_stats_t curr_stats = {
			.began = match_info["began_unix"],
		};
		for (const henifig::value_t& stat : stat_list) {
			curr_stats[stat] = match_info[stat];
		}
		for (const auto& stat : stat_worth) {
			curr_stats.points() += get_points(match_info[stat.first].get <size_t>(), stat_worth.at(stat.first));
		}
		player_stats[name].push_back(curr_stats);
	}
	for (auto& x : player_stats | std::views::values) {
		std::ranges::sort(x, [](player_stats_t& s1, player_stats_t& s2) {
			return s1.points() > s2.points();
		});
	}
	std::ranges::sort(data.players, [&options, &player_stats](const std::string& p1, const std::string& p2) {
		const int points1 = get_total_points(p1, options, player_stats);
		const int points2 = get_total_points(p2, options, player_stats);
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
		x.resize(std::min <size_t>(x.size(), options.max_matches));
	}
	for (auto& x : player_stats | std::views::values) {
		std::ranges::sort(x, [](const player_stats_t& s1, const player_stats_t& s2) {
			return s1.began < s2.began;
		});
	}

	for (int i = 0; i < data.players.size(); i++) {
		const std::string& player_name = data.players[i];
		if (i != 0 && get_total_points(player_name, options, player_stats) == get_total_points(data.players[i - 1], options, player_stats)) {
			data.fair_placements[player_name] = data.fair_placements[data.players[i - 1]];
		}
		else {
			data.fair_placements[player_name] = i + 1;
		}
		if (i == 0 || data.places.rbegin()->first != data.fair_placements[player_name]) {
			data.places[data.fair_placements[player_name]] = 1;
		}
		else {
			++data.places.rbegin()->second;
		}
	}

	// const auto set_rowspan = [](const int fair_placement) -> std::string {
	// 	if (places[fair_placement] > 1) {
	// 		return std::format(R"( rowspan="{}")", places[fair_placement]);
	// 	}
	// 	return "";
	// };

	for (int i = 0; i < data.players.size(); i++) {
		const std::string& player_name = data.players[i];
		const int matches = player_stats[player_name].size();

		std::string stat_name;
		std::string class_name;
		std::string stat_value;
		int max_stat;
		int stat_sum;

		// I think it's fair that the table should always show the placement, the player/team and the total points.
		// Until this format being hardcoded becomes an issue, I'm leaving this as-is.
		html << indent(3) << "<tr>" << '\n';

		stat_name = "standing";
		html << indent(4) << "<td";
		append_class(class_name, element_classes.at(stat_name));
		const int fair_placement = data.fair_placements[data.players[i]];
		const int place_count = data.places[data.fair_placements[data.players[i]]];
		if (i + 1 != fair_placement && i + 1 < fair_placement + place_count) {
			append_class(class_name, "fair-placement");
		}
		html << set_class(class_name) << '>';
		if (i + 1 == fair_placement) {
			html << data.fair_placements[player_name];
		}
		html << "</td>" << '\n';
		html << '\n';

		stat_name = "player";
		html << indent(4) << "<td";
		html << set_class(element_classes.at(stat_name).get <std::string>());
		html << ">";
		html << data.players[i] << "</td>" << '\n';
		html << '\n';

		const auto put_stats = [&](const std::string& stat) {
			max_stat = 0;
			stat_sum = 0;
			for (int j = 0; j < matches; j++) {
				const int max_stat_value = player_stats[player_name][max_stat][stat];
				const int curr_stat_value = player_stats[player_name][j][stat];
				stat_sum += curr_stat_value;
				if (less_is_more(stat)) {
					if (max_stat_value > curr_stat_value) {
						max_stat = j;
					}
				}
				else {
					if (max_stat_value < curr_stat_value) {
						max_stat = j;
					}
				}
			}
			for (int j = 0; j < options.max_matches; j++) {
				stat_value.clear();
				class_name.clear();
				html << indent(4) << "<td";
				const std::vector <std::string> classes = tokenise_classes(element_classes.at(stat).get <std::string>());
				if (std::ranges::contains(classes, "multistat") && j == 0) {
					append_class(class_name, "multistat");
				}
				if (j < matches) {
					if (player_stats[player_name][j][stat] == player_stats[player_name][max_stat][stat]) {
						append_class(class_name, "stat-highest");
					}
					stat_value = std::to_string(player_stats[player_name][j][stat]);
				}
				else {
					append_class(class_name, "na");
				}
				html << set_class(class_name);
				html << ">\n";
				html << indent(5);
				if (!stat_value.empty()) {
					html << stat_value << '\n';
					if (stat != "points") {
						html << indent(5);
						html << std::format(
							R"(<footer class="point-gain">+{})", get_points(player_stats[player_name][j][stat], stat_worth.at(stat))
						) << "</footer>\n";
					}
				}
				else {
					html << '-';
				}
				html << indent(4);
				html << "</td>" << '\n';
			}
			html << '\n';
			if (!less_is_more(stat)) {
				html << indent(4) << std::format(R"(<td class="multistat-total">{}</td>)", stat_sum) << '\n';
			}
		};
		for (const std::string& stat : stat_list) {
			put_stats(stat);
		}
		put_stats("points");
	}
	html << indent(2) << "</tbody>" << '\n';
	html << indent() << "</table>" << '\n';
	html << indent() << R"(<footer style="text-align: center; font-size: 16px;">Built with &#128151; and a little bit of <a href="../../FTM">FUNament Table Maker</a>.</p></footer>)" << '\n';
	html << "</body>" << '\n';
	html << "</html>" << '\n';
	return true;
}
