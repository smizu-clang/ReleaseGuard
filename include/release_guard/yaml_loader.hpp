#pragma once

#include "release_guard/diagnostic.hpp"

#include <yaml-cpp/yaml.h>

#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace release_guard {

struct YamlResult {
    std::optional<YAML::Node> document;
    std::vector<Diagnostic> diagnostics;

    [[nodiscard]] bool succeeded() const noexcept { return document.has_value(); }
};

// Each manifest file must contain exactly one non-empty YAML document.
[[nodiscard]] YamlResult parse_yaml(std::string_view text,
                                    const std::filesystem::path& source = {});
[[nodiscard]] YamlResult load_yaml(const std::filesystem::path& source);

} // namespace release_guard
