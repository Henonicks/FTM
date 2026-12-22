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


	/// ------------------------------
	// GNU C++ stoi port - the MinGW compiler's version crashes if the function tries to parse a number
	// followed by non-number characters. This port makes this library cross-compatible between MinGW and other compilers.
	// Names have been changed to be prefixed with "port" both just in case and to shut clangd up.
	namespace port_gnu_cxx _GLIBCXX_VISIBILITY(default) {
		_GLIBCXX_BEGIN_NAMESPACE_VERSION

		  // Helper for all the sto* functions.
		  template<typename port_TRet, typename _Ret = port_TRet, typename port_CharT,
			   typename... port_Base>
			_Ret
			port_stoa(port_TRet (*port_convf) (const port_CharT*, port_CharT**, port_Base...),
			   const char* port_name, const port_CharT* port_str, std::size_t* port_idx,
			   port_Base... port_base)
		{
			_Ret port_ret;

			port_CharT* port_endptr;

			struct port_Save_errno {
				port_Save_errno() : port_M_errno(errno) { errno = 0; }
				~port_Save_errno() { if (errno == 0) errno = port_M_errno; }
				int port_M_errno;
			} const port_save_errno;

			struct port_Range_chk {
				static bool
				port_S_chk(port_TRet, std::false_type) { return false; }

				static bool
				port_S_chk(port_TRet port_val, std::true_type) // only called when _Ret is int
				{
					return port_val < port_TRet(::__gnu_cxx::__numeric_traits<int>::__min)
					  || port_val > port_TRet(::__gnu_cxx::__numeric_traits<int>::__max);
				}
			};

			const port_TRet port_tmp = port_convf(port_str, &port_endptr, port_base...);

			if (port_endptr == port_str)
				return port_tmp;
			else if (errno == ERANGE
			|| port_Range_chk::port_S_chk(port_tmp, std::is_same<_Ret, int>{}))
				std::__throw_out_of_range(port_name);
			else
				port_ret = port_tmp;

			if (port_idx)
				*port_idx = port_endptr - port_str;

			return port_ret;
		}
	}

	inline int
	  stoi(const std::string& port_str, size_t* port_idx = 0, int port_base = 10)
		{ return port_gnu_cxx::port_stoa<long, int>(&std::strtol, "stoi", port_str.c_str(),
						  port_idx, port_base); }

	/// ------------------------------

	namespace options
	{
		// if true, first line of file will be treated as header.
		inline bool header = true;
		// if true, output json will be beautified.
		inline bool beautify = false;
		// name (key) of the entire json will be set as 'json_name'.
		inline std::string json_name = "data";
		// default delimiter to separate the columns
		inline char delimiter = ',';
	} // namespace options

	inline std::optional <nlohmann::json> convert(const std::string_view file_path)
	{
		if (file_path.empty())
		{
			std::cerr << "at least provide a filename :(\n";
			return std::nullopt;
		}

		csv_t csv_data;

		std::ifstream ifs(file_path.data());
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
