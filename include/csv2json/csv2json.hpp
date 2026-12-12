/* Found this @ https://github.com/karamanh/csv2json/blob/master/src/main.cpp,
 * edited to make it function like a library and simplified as I don't need some of the options
*/

#pragma once

#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <functional>
#include <nlohmann/json.hpp>

#include <ext/numeric_traits.h>

#define UNUSED(x) ((void)(x))

using csv_t = std::vector<std::vector<std::string>>;
using callback_t = std::function<void(const std::string &)>;

namespace csv2json {
	namespace __gnu_cxx _GLIBCXX_VISIBILITY(default) {
		_GLIBCXX_BEGIN_NAMESPACE_VERSION

		  // Helper for all the sto* functions.
		  template<typename _TRet, typename _Ret = _TRet, typename _CharT,
			   typename... _Base>
			_Ret
			__stoa(_TRet (*__convf) (const _CharT*, _CharT**, _Base...),
			   const char* __name, const _CharT* __str, std::size_t* __idx,
			   _Base... __base)
		{
			_Ret __ret;

			_CharT* __endptr;

			struct _Save_errno {
				_Save_errno() : _M_errno(errno) { errno = 0; }
				~_Save_errno() { if (errno == 0) errno = _M_errno; }
				int _M_errno;
			} const __save_errno;

			struct _Range_chk {
				static bool
				_S_chk(_TRet, std::false_type) { return false; }

				static bool
				_S_chk(_TRet __val, std::true_type) // only called when _Ret is int
				{
					return __val < _TRet(::__gnu_cxx::__numeric_traits<int>::__min)
					  || __val > _TRet(::__gnu_cxx::__numeric_traits<int>::__max);
				}
			};

			const _TRet __tmp = __convf(__str, &__endptr, __base...);

			if (__endptr == __str)
				return __tmp;
			else if (errno == ERANGE
			|| _Range_chk::_S_chk(__tmp, std::is_same<_Ret, int>{}))
				std::__throw_out_of_range(__name);
			else
				__ret = __tmp;

			if (__idx)
				*__idx = __endptr - __str;

			return __ret;
		}
	}

	inline int
	  stoi(const std::string& __str, size_t* __idx = 0, int __base = 10)
		{ return __gnu_cxx::__stoa<long, int>(&std::strtol, "stoi", __str.c_str(),
						  __idx, __base); }

	namespace options
	{
		// if true, first line of file will be treated as header.
		bool header = true;
		// if true, output json will be beautified.
		bool beautify = false;
		// name (key) of the entire json will be set as 'json_name'.
		std::string json_name = "data";
		// default delimiter to separate the columns
		char delimiter = ',';
	} // namespace options

	inline std::optional <nlohmann::json> convert(const std::string_view smthidkwhateverfuckoffcunt = "")
	{
		std::map<std::string, std::shared_ptr<callback_t>> flags;

		flags["-h"] = flags["--help"] = std::make_shared<callback_t>([](const std::string &next_arg) {
			UNUSED(next_arg);
			std::cout << "csv2json 0.1 - compiled: " << __DATE__ " " __TIME__ "\n"
						"options:\n\t-h, --help\tprints this helpful message\n"
						"\t-b, --beautify\tjson output will be beautified\n"
						"\t-d, --delimiter\tmust be followed by a single character such as ';' or the word `tab` if the input file is tab separated. default is comma (,)\n"
						"\t-n, --noheader\tfirst line will not be treated as header, field names will be automatically generated\n"
						"example use:\n\tcsv2json meta/sample/points.csv --beautify\n"
						"\tcsv2json meta/sample/points-noheader.csv --beautify --noheader\n"
						"\tcsv2json meta/sample/points-tab-separated.csv --delimiter tab --beautify\n"
						"\nhk@hasankaraman.dev\n";
			std::exit(EXIT_SUCCESS); });

		flags["-n"] = flags["--noheader"] = std::make_shared<callback_t>([&](const std::string &next_arg) {
			UNUSED(next_arg);
			options::header = false; });

		flags["-b"] = flags["--beautify"] = std::make_shared<callback_t>([&](const std::string &next_arg) {
			UNUSED(next_arg);
			options::beautify = true; });

		flags["-d"] = flags["--delimiter"] = std::make_shared<callback_t>([&](const std::string &next_arg) {
			if (next_arg.size() == 1)
				options::delimiter = next_arg.at(0);
			else if (next_arg == "tab")
			{
				options::delimiter = '\t';
			}
			else
			{
				std::cerr << "invalid delimiter! try something like ','." << std::endl;
			} });

		int argc = 2;
		char** argv;
		std::vector<std::string> args;
		{
			/** we skip the index 0 of argv */
			if (argc > 1) {
				// args = std::vector<std::string>(argv + 1, argv + argc);
			}
			else
			{
				(*flags["--help"])("");
				return std::nullopt;
			}
		}

		std::string file_path = "../receptacle/matches.csv";
		for (auto arg = args.begin(); arg != args.end(); ++arg)
		{
			if (flags.count(*arg))
			{
				std::string next_arg;
				if (std::next(arg) != args.end())
				{
					next_arg = *std::next(arg);
				}
				(*flags[*arg])(next_arg);
			}
			if (arg == args.begin())
				file_path = *arg;
		}

		if (file_path.empty())
		{
			std::cerr << "at least provide a filename :(\n";
			return std::nullopt;
		}

		csv_t csv_data;

		std::ifstream ifs(file_path);
		if (ifs.is_open())
		{
			std::string line;
			while (std::getline(ifs, line))
			{
				std::string token;
				std::vector<std::string> tokens;
				std::istringstream iss(line);
				while (std::getline(iss, token, options::delimiter))
				{
					tokens.push_back(token);
				}
				csv_data.push_back(tokens);
			}
			ifs.close();
		}
		else
		{
			std::cerr << "file '" << file_path << "' not found\n";
			return std::nullopt;
		}

		std::vector<std::string> headers;
		{
			if (options::header)
				headers = csv_data[0];
			else
				for (std::size_t i = 0; i < csv_data[0].size(); i++)
					headers.push_back(std::string("d_") + std::to_string(i));
		}

		nlohmann::json j;
		j["data"] = nlohmann::json::array();

		auto first = options::header ? ++csv_data.begin() : csv_data.begin();
		for (auto row = first; row != csv_data.end(); ++row)
		{
			nlohmann::json j1;
			for (std::size_t i = 0; i < row->size(); i++)
			{
				/** if column of a row is an empty string, we call it null */
				if (row->at(i).empty())
				{
					j1[headers[i]] = nullptr;
				}
				else
				{
					/** check if string represents an integer. */
					try
					{
						size_t index = -1;
						int val = csv2json::stoi(row->at(i), &index);
						if (index == row->at(i).size())
						{
							j1[headers[i]] = val;
							continue;
						}
					}
					catch (...) {}

					/** check if string represents a float. */
					try
					{
						size_t index = -1;
						double val = std::stod(row->at(i), &index);
						if (index == row->at(i).size())
						{
							j1[headers[i]] = val;
							continue;
						}
					}
					catch (...) {}

					/** if string is not empty (null), integer or double
					 * we pass the string itself. */
					j1[headers[i]] = row->at(i);
				}
			}
			j["data"].push_back(j1);
		}

		return j;
	}
}
