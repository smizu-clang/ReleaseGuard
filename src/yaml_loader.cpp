#include "release_guard/yaml_loader.hpp"

#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>

namespace release_guard {
namespace {
YamlResult failure(const std::filesystem::path& source, std::string code,
                   std::string message, std::size_t line = 0, std::size_t column = 0) {
    return {std::nullopt, {{Severity::error, std::move(code), source, line, column,
                            std::move(message)}}};
}
}

YamlResult parse_yaml(std::string_view text, const std::filesystem::path& source) {
    try {
        const auto documents = YAML::LoadAll(std::string(text));
        if (documents.empty() || (documents.size() == 1 && documents.front().IsNull())) {
            return failure(source, "RG101", "Expected a non-empty YAML document.");
        }
        if (documents.size() != 1) {
            return failure(source, "RG102", "Expected exactly one YAML document per file.");
        }
        return {documents.front(), {}};
    } catch (const YAML::Exception& exception) {
        const auto& mark = exception.mark;
        const auto line = mark.line >= 0 ? static_cast<std::size_t>(mark.line) + 1 : 0;
        const auto column = mark.column >= 0 ? static_cast<std::size_t>(mark.column) + 1 : 0;
        return failure(source, "RG100", exception.msg, line, column);
    }
}

YamlResult load_yaml(const std::filesystem::path& source) {
    std::error_code status_error;
    if (!std::filesystem::is_regular_file(source, status_error)) {
        return failure(source, "RG103", "Expected a readable regular file.");
    }
    std::ifstream input(source, std::ios::binary);
    if (!input) {
        return failure(source, "RG103", "Could not open file for reading.");
    }
    try {
        const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        if (input.bad()) {
            return failure(source, "RG103", "Could not read file.");
        }
        return parse_yaml(text, source);
    } catch (const std::ios_base::failure&) {
        return failure(source, "RG103", "Could not read file.");
    }
}

} // namespace release_guard
