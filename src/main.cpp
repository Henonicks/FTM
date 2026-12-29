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

#include "ftm/lib/ftm.hpp"
#include "ftm/launch_options.hpp"

#include "csv2json/csv2json.hpp"

int main(const int argc, const char* argv[]) {
	ftm::pass_options(argc, argv);
	// buffer io to prevent race conditions (I think)
	std::ios_base::sync_with_stdio(false);
	std::cin.tie(nullptr);
	std::cout.tie(nullptr);

	for (;ftm::curr_opt() < argc; ftm::adv_opt()) {
		try {
			ftm::exec(argv[ftm::curr_opt()]);
		}
		catch (const std::out_of_range&) {
			std::cerr << "Undefined command: `" << argv[ftm::curr_opt()] << "`. Aborting.\n";
			return 1;
		}
	}

	std::cout << std::format("Converting {} into {}.", ftm::opts.input_file, ftm::opts.output_file) << std::endl;
	if (!ftm::confirm()) {
		return 0;
	}

	if (!ftm::FUNAMENT_NUMBER_SET) {
		std::cout << "Enter the FUNament №: " << std::flush;
		std::cin >> ftm::opts.funament_number;
	}

	if (!ftm::FUNAMENT_DATE_TIME_SET) {
		std::cout << "Enter the FUNament date: " << std::flush;
		std::string date;
		std::cin.ignore(std::numeric_limits <std::streamsize>::max(), '\n');
		std::getline(std::cin, date);
		if (date.empty()) {
			date = DEFAULT_DATE;
		}
		std::cout << "Enter the FUNament time (UTC): " << std::flush;
		std::string time;
		std::getline(std::cin, time);
		if (time.empty()) {
			time = DEFAULT_TIME;
		}
		ftm::opts.funament_date_time = make_date_time(date, time);
	}

	// assume we mean killrace cuz the deadline is too tight for me (I barely missed it btw)
	const bool failure = !ftm::convert();
	if (!failure) {
		std::cout << "Done!\n";
	}
	return failure;
}
