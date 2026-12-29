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


#include "ftm/lib/ftm.hpp"

#include "ftm/lib/killrace.hpp"

#include <csv2json/csv2json.hpp>

#include <iostream>
#include <fstream>
#include <unordered_set>

bool ftm::confirm() {
	std::cout << "Confirm (y/n): " << std::flush;
	if (AUTOCONFIRM) {
		std::cout << "Autoconfirmed." << std::endl;
		return true;
	}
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

bool ftm::convert(const options_t& options, meta_t meta) {
	if (options.generate_players) {
		if (!generate_players(options)) {
			return false;
		}
	}
	auto res = csv2json::convert(options.input_file);
	if (!res) {
		std::cout << "Error occured, aborting." << std::endl;
		return false;
	}
	nlohmann::json json = std::move(res.value()["data"]);

	if (meta.players.empty()) {
		std::ifstream players_file;
		players_file.open(options.player_file.data());

		if (!players_file.is_open()) {
			std::cerr << "Couldn't open the player list!\n";
			return false;
		}
		std::unordered_set <std::string> unique_players;
		std::unordered_map <std::string, std::string> json_players;
		for (const nlohmann::json& x : json) {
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
				meta.players.push_back(json_players[lower_curr_player]);
				unique_players.insert(lower_curr_player);
			}
		}
	}

	switch (scrim_type_from_str(options.scrim_type_str)) {
	case scrim_types::killrace_solo:
		return convert_killrace(json, options, meta);
	default:
		std::cerr << "Scrim type unimplemented!\n";
		return false;
	}
}

std::string_view ftm::options_t::get_seasonal_type() const { // make member of options_t
	if (this->jolly) {
		return "jolly";
	}
	return "normal";
}

bool ftm::generate_players(const options_t& options) {
	std::cout << std::format("Generating {} based on which players showed up.", options.player_file) << std::endl;
	if (!confirm()) {
		return true;
	}
	std::ofstream players_write;
	players_write.open(options.player_file.data());
	if (!players_write.is_open()) {
		std::cerr << "Couldn't open the file for writing! Aborting.\n";
		return false;
	}
	std::cout << std::format("Converting {} into a JSON file.", options.input_file) << std::endl;
	auto res = csv2json::convert(options.input_file);
	if (!res) {
		std::cout << "Error occured, aborting." << std::endl;
		return false;
	}
	nlohmann::json json = std::move(res.value());
	std::unordered_set <std::string> players_file;
	std::cout << "Writing players." << std::endl;
	for (const auto& x : json) {
		const std::string curr_player = trim_off_quotes(x["player"].get <std::string>());
		if (!players_file.contains(curr_player)) {
			players_write << curr_player << '\n';
			players_file.insert(curr_player);
		}
	}
	std::cout << "Done!\n";
	return true;
}
