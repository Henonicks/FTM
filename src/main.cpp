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
	pass_options(argc, argv);
	// buffer io to prevent race conditions (I think)
	std::ios_base::sync_with_stdio(false);
	std::cin.tie(nullptr);
	std::cout.tie(nullptr);

	for (;curr_opt() < argc; adv_opt()) {
		try {
			exec(argv[curr_opt()]);
		}
		catch (const std::out_of_range&) {
			std::cerr << "Undefined command: `" << argv[curr_opt()] << "`. Aborting.\n";
			return 1;
		}
	}

	if (GENERATE_PLAYERS) {
		std::cout << std::format("Generating {} based on which players showed up.\nConfirm (y/n): ", PLAYER_FILE) << std::flush;
		if (!confirm()) {
			return 0;
		}
		std::ofstream players_write;
		players_write.open(PLAYER_FILE.data());
		if (!players_write.is_open()) {
			std::cerr << "Couldn't open the file for writing! Aborting.\n";
			return 1;
		}
		std::cout << std::format("Converting {} into a JSON file.", INPUT_FILE) << std::endl;
		auto res = csv2json::convert(INPUT_FILE);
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

	std::cout << std::format("Converting {} into {}.\nConfirm (y/n): ", INPUT_FILE, OUTPUT_FILE) << std::flush;
	if (!confirm()) {
		return 0;
	}

	if (!FUNAMENT_NUMBER_SET) {
		std::cout << "Enter the FUNament №: " << std::flush;
		std::cin >> FUNAMENT_NUMBER;
	}

	if (!FUNAMENT_DATE_TIME_SET) {
		std::cout << "Enter the FUNament date: " << std::flush;
		std::string date;
		std::cin.ignore(std::numeric_limits <std::streamsize>::max(), '\n');
		std::getline(std::cin, date);
		if (!date.empty()) {
			FUNAMENT_DATE = date;
		}
		std::cout << "Enter the FUNament time (UTC): " << std::flush;
		std::string time;
		std::getline(std::cin, time);
		if (!time.empty()) {
			FUNAMENT_TIME = time;
		}
		FUNAMENT_DATE_TIME = std::format("{} @ {}", FUNAMENT_DATE, FUNAMENT_TIME);
	}

	auto res = csv2json::convert(INPUT_FILE);
	if (!res) {
		std::cout << "Error occured, aborting." << std::endl;
		return 1;
	}
	nlohmann::json json = std::move(res.value());

	{
		std::ifstream players_file;
		players_file.open(PLAYER_FILE.data());

		if (!players_file.is_open()) {
			std::cerr << "Couldn't open the player list!\n";
			return 1;
		}
		std::unordered_set <std::string> unique_players;
		std::unordered_map <std::string, std::string> json_players;
		for (const nlohmann::json& x : json["data"]) {
			const std::string curr_player = trim_off_quotes(x["player"].get <std::string>());
			const std::string lower_curr_player = to_lower(curr_player);
			json_players[lower_curr_player] = curr_player;
		}
		std::string curr_player;
		while (players_file >> std::ws && std::getline(players_file, curr_player)) {
			std::erase(curr_player, '\r');
			std::erase(curr_player, '\n');
			const std::string lower_curr_player = to_lower(curr_player);
			if (!unique_players.contains(lower_curr_player) && json_players.contains(lower_curr_player)) {
				players.push_back(json_players[lower_curr_player]);
				unique_players.insert(lower_curr_player);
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
