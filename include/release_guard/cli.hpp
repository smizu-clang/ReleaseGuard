#pragma once

#include <iosfwd>
#include <span>
#include <string_view>

namespace release_guard {

// Arguments exclude the executable name.
int run_cli(std::span<const std::string_view> arguments,
            std::ostream& output, std::ostream& errors);

} // namespace release_guard
