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

#include "csv2json/csv2json.hpp"

bool confirm() {
	char c;
	while (std::cin >> c) {
		if (tolower(c) != 'y' && tolower(c) != 'n') {
			std::cout << "Invalid choice." << std::endl;
		}
		else if (tolower(c) == 'y') {
			std::cout << "Proceeding." << std::endl;
			return true;
		}
		else {
			std::cout << "ok nvm" << std::endl;
			break;
		}
	}
	return false;
}

int main() {
	// buffer io to prevent race conditions
	std::ios_base::sync_with_stdio(false);
	std::cin.tie(nullptr);
	std::cout.tie(nullptr);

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
		std::cerr << "Couldn't open the player list!\n"; // TODO: I don't know how but the cout keeps getting in front
		std::cout << "Including every player. Confirm (y/n): " << std::flush;
		if (!confirm()) {
			return 1;
		}
		std::unordered_set <std::string> unique_players;
		for (const auto& x : json["data"]) {
			const std::string curr_player = trim_off_quotes(x["player"].get <std::string>());
			if (!unique_players.contains(curr_player)) {
				players.push_back(curr_player);
				unique_players.insert(curr_player);
			}
		}
	}
	else {
		std::unordered_set <std::string> unique_players;
		std::string curr_player;
		while (std::getline(players_file, curr_player)) {
			if (!unique_players.contains(curr_player)) {
				players.push_back(curr_player);
				unique_players.insert(curr_player);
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
