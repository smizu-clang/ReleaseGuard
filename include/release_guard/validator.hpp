#pragma once

#include "release_guard/diagnostic.hpp"

#include <yaml-cpp/yaml.h>

#include <filesystem>
#include <vector>

namespace release_guard {

// Validates the currently supported subset of the singleton 1.10.0 schema.
[[nodiscard]] std::vector<Diagnostic> validate_singleton(
    const YAML::Node& document, const std::filesystem::path& source = {});

} // namespace release_guard
