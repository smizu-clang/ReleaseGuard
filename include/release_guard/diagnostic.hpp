#pragma once

#include <cstddef>
#include <filesystem>
#include <ostream>
#include <string>

namespace release_guard {

enum class Severity { warning, error };

struct Diagnostic {
    Severity severity;
    std::string code;
    std::filesystem::path source;
    // One-based positions; zero means unavailable.
    std::size_t line = 0;
    std::size_t column = 0;
    std::string message;
};

void print_diagnostic(std::ostream& output, const Diagnostic& diagnostic);

} // namespace release_guard
