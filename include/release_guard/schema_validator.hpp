#pragma once

#include "release_guard/diagnostic.hpp"
#include <yaml-cpp/yaml.h>
#include <filesystem>
#include <string_view>
#include <vector>

namespace release_guard {

// Validates the supported JSON Schema keywords used by the bundled 1.28.0 schemas.
[[nodiscard]] std::vector<Diagnostic> validate_schema_128(
    const YAML::Node& document, std::string_view type, const std::filesystem::path& source);

}
