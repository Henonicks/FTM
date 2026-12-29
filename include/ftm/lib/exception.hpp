#pragma once

#include <exception>

namespace ftm {
	struct missing_launch_option_argument_exception : std::exception {
		[[nodiscard]] const char* what() const noexcept override {
			return "Missing launch option argument!";
		}
	};
}
