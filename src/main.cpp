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


// This project was rushed due to my personal life. Expect a lot of hardcode.

#include <unordered_set>

#include "ftm/ftm.hpp"
#include "ftm/launch_options.hpp"

#include "csv2json/csv2json.hpp"

int main(const int argc, const char* argv[]) {
	// buffer io to prevent race conditions
	std::ios_base::sync_with_stdio(false);
	std::cin.tie(nullptr);
	std::cout.tie(nullptr);

	for (int i = 1; i < argc; i++) {
		try {
			launch_option_functions.at(argv[i])({});
		}
		catch (const std::exception&) {
			std::cerr << "Undefined command: " << argv[i] << ". Aborting.\n";
			return 1;
		}
	}

	if (GENERATE_PLAYERS) {
		std::cout << "Generating ../receptacle/players.txt based on which players showed up.\nConfirm (y/n): " << std::flush;
		if (!confirm()) {
			return 0;
		}
		std::ofstream players_write;
		players_write.open("../receptacle/players.txt");
		if (!players_write.is_open()) {
			std::cerr << "Couldn't open the file for writing! Aborting.\n";
			return 1;
		}
		std::cout << "Converting ../receptacle/matches.csv into a JSON file." << std::endl;
		auto res = csv2json::convert("../receptacle/matches.csv");
		if (!res) {
			std::cout << "Error occured, aborting." << std::endl;
			return 1;
		}
		nlohmann::json json = std::move(res.value());
		std::unordered_set <std::string> players_file;
		std::cout << "Writing players." << std::endl;
		for (const auto& x : json["data"]) {
			const std::string curr_player = trim_off_quotes(x["player"].get <std::string>());
			if (!players_file.contains(curr_player)) {
				players_write << curr_player << '\n';
				players_file.insert(curr_player);
			}
		}
		std::cout << "Done!\n";
		return 0;
	}

	std::cout << "Converting ../receptacle/matches.csv into leaderboard.html.\nConfirm (y/n): " << std::flush;
	if (!confirm()) {
		return 0;
	}
	std::cout << "Enter the funament №: " << std::flush;
	std::cin >> funament_number;
	std::cout << std::endl;

	auto res = csv2json::convert("../receptacle/matches.csv");
	if (!res) {
		std::cout << "Error occured, aborting." << std::endl;
		return 1;
	}
	nlohmann::json json = std::move(res.value());

	std::ifstream players_file;
	players_file.open("../receptacle/players.txt");

	if (!players_file.is_open()) {
		std::cerr << "Couldn't open the player list!\n";
		return 1;
	}
	std::unordered_set <std::string> unique_players;
	std::string curr_player;
	while (std::getline(players_file, curr_player)) {
		std::cout << curr_player << ' ' << (int)curr_player.size() << '\n';
		for (const nlohmann::json& x : json["data"]) {
			const std::string json_name = trim_off_quotes(x["player"].get <std::string>());
			std::cout << x["player"].get <std::string>() << ' ' << x["player"].size() << '\n';
			const std::string lower_curr_player = to_lower(curr_player);
			if (to_lower(json_name) == lower_curr_player) {
				if (!unique_players.contains(lower_curr_player)) {
					players.push_back(json_name);
					unique_players.insert(lower_curr_player);
				}
			}
		}
	}
	// assume we mean killrace cuz the deadline is too tight for me (I barely missed it btw)
	constexpr auto scrim_type{scrim_types::killrace};
	const bool failure = !convert(json["data"], scrim_type);
	if (!failure) {
		std::cout << "Done!\n";
	}
	return failure;
}
