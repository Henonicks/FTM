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


#include "ftm/ftm.hpp"

#include "ftm/killrace.hpp"

#include <iostream>

bool confirm() {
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

bool convert(const nlohmann::json& json, const scrim_types scrim_type) {
	switch (scrim_type) {
	case scrim_types::killrace:
		return convert_killrace(json);
	default:
		std::cerr << "Scrim type unimplemented!\n";
		return false;
	}
}

std::string_view get_seasonal_type() {
	if (JOLLY) {
		return "jolly";
	}
	return "normal";
}
