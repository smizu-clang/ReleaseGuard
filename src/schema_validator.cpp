#include "release_guard/schema_validator.hpp"
#include "embedded_schemas.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <system_error>
#include <utility>

namespace release_guard {
namespace {

const YAML::Node& schema_for(std::string_view type) {
    static const std::map<std::string, YAML::Node, std::less<>> schemas{
        {"singleton", YAML::Load(std::string(schemas::singleton))},
        {"version", YAML::Load(std::string(schemas::version))},
        {"installer", YAML::Load(std::string(schemas::installer))},
        {"defaultLocale", YAML::Load(std::string(schemas::defaultLocale))},
        {"locale", YAML::Load(std::string(schemas::locale))}
    };
    static const YAML::Node empty;
    const auto found = schemas.find(type);
    return found == schemas.end() ? empty : found->second;
}

std::size_t character_count(const std::string& value) {
    return static_cast<std::size_t>(std::count_if(value.begin(), value.end(), [](unsigned char c) {
        return (c & 0xc0) != 0x80;
    }));
}

bool integer_value(const std::string& value, long long& number) {
    const auto result = std::from_chars(value.data(), value.data() + value.size(), number);
    return result.ec == std::errc{} && result.ptr == value.data() + value.size();
}

bool matches_type(const YAML::Node& node, const std::string& type) {
    if (type == "null") return node.IsNull();
    if (type == "object") return node.IsMap();
    if (type == "array") return node.IsSequence();
    if (type == "string") return node.IsScalar();
    if (type == "integer" && node.IsScalar()) {
        long long value = 0;
        return node.Tag() != "!" && integer_value(node.Scalar(), value);
    }
    if (type == "boolean" && node.IsScalar()) {
        return node.Tag() != "!" && (node.Scalar() == "true" || node.Scalar() == "false");
    }
    return false;
}

class SchemaValidator {
public:
    SchemaValidator(const YAML::Node& schema, const std::filesystem::path& source)
        : schema_(schema), source_(source) {}

    std::vector<Diagnostic> run(const YAML::Node& document) {
        if (!schema_.IsMap()) {
            report(document, "$", "Unsupported manifest type.");
        } else {
            check(document, schema_, "$");
        }
        return std::move(diagnostics_);
    }

private:
    void report(const YAML::Node& node, const std::string& path, std::string message) {
        const auto mark = node.Mark();
        diagnostics_.push_back({Severity::error, "RG300", source_,
            mark.line >= 0 ? static_cast<std::size_t>(mark.line) + 1 : 0,
            mark.column >= 0 ? static_cast<std::size_t>(mark.column) + 1 : 0,
            path + ": " + std::move(message)});
    }

    void check(const YAML::Node& node, const YAML::Node& rule, const std::string& path) {
        if (!rule.IsMap()) return;
        const auto ref = rule["$ref"];
        if (ref && ref.IsScalar()) {
            constexpr std::string_view prefix = "#/definitions/";
            const auto& name = ref.Scalar();
            if (name.starts_with(prefix)) {
                const auto definition = schema_["definitions"][name.substr(prefix.size())];
                if (definition) check(node, definition, path);
                else report(node, path, "Unknown schema reference.");
            } else {
                report(node, path, "Unsupported schema reference.");
            }
            return;
        }
        const auto type = rule["type"];
        if (type) {
            bool matches = false;
            if (type.IsScalar()) matches = matches_type(node, type.Scalar());
            else if (type.IsSequence()) {
                for (const auto& item : type) matches = matches || matches_type(node, item.Scalar());
            }
            if (!matches) {
                report(node, path, "Unexpected value type.");
                return;
            }
        }
        const auto constant = rule["const"];
        if (constant && (!node.IsScalar() || node.Scalar() != constant.Scalar())) {
            report(node, path, "Expected " + constant.Scalar() + ".");
        }
        const auto choices = rule["enum"];
        if (choices && choices.IsSequence()) {
            bool found = false;
            for (const auto& choice : choices) {
                if ((node.IsNull() && choice.IsNull()) ||
                    (node.IsScalar() && choice.IsScalar() && node.Scalar() == choice.Scalar())) found = true;
            }
            if (!found) report(node, path, "Value is not in the allowed list.");
        }
        const auto negation = rule["not"];
        if (negation && negation["enum"] && node.IsScalar()) {
            for (const auto& excluded : negation["enum"]) {
                if (excluded.IsScalar() && excluded.Scalar() == node.Scalar()) {
                    report(node, path, "Value is excluded by the schema.");
                }
            }
        }
        const auto alternatives = rule["oneOf"];
        if (alternatives && alternatives.IsSequence()) {
            std::size_t matches = 0;
            for (const auto& alternative : alternatives) {
                const auto before = diagnostics_.size();
                check(node, alternative, path);
                if (diagnostics_.size() == before) ++matches;
                diagnostics_.resize(before);
            }
            if (matches != 1) report(node, path, "Expected exactly one schema alternative.");
        }
        if (node.IsMap()) {
            const auto required = rule["required"];
            if (required && required.IsSequence()) {
                for (const auto& key : required) {
                    if (!node[key.Scalar()]) report(node, path, "Missing required field " + key.Scalar() + ".");
                }
            }
            const auto properties = rule["properties"];
            std::set<std::string> keys;
            for (const auto& entry : node) {
                if (!entry.first.IsScalar()) {
                    report(entry.first, path, "Mapping keys must be scalars.");
                    continue;
                }
                const auto& key = entry.first.Scalar();
                if (!keys.insert(key).second) report(entry.first, path, "Duplicate field " + key + ".");
                if (properties && properties[key]) check(entry.second, properties[key], path + "." + key);
            }
        }
        if (node.IsSequence()) {
            const auto minimum = rule["minItems"];
            const auto maximum = rule["maxItems"];
            if (minimum && node.size() < minimum.as<std::size_t>()) report(node, path, "Too few items.");
            if (maximum && node.size() > maximum.as<std::size_t>()) report(node, path, "Too many items.");
            const auto items = rule["items"];
            const auto unique = rule["uniqueItems"];
            std::set<std::string> seen;
            std::size_t index = 0;
            for (const auto& item : node) {
                const auto item_path = path + "[" + std::to_string(index++) + "]";
                if (unique && unique.as<bool>() && !seen.insert(YAML::Dump(item)).second)
                    report(item, item_path, "Duplicate item.");
                if (items) check(item, items, item_path);
            }
        }
        if (node.IsScalar()) {
            const auto& value = node.Scalar();
            const auto minimum_length = rule["minLength"];
            const auto maximum_length = rule["maxLength"];
            if (minimum_length && character_count(value) < minimum_length.as<std::size_t>())
                report(node, path, "Value is too short.");
            if (maximum_length && character_count(value) > maximum_length.as<std::size_t>())
                report(node, path, "Value is too long.");
            const auto pattern = rule["pattern"];
            if (pattern) {
                const auto& expression = pattern.Scalar();
                auto [it, inserted] = patterns_.try_emplace(expression, expression);
                if (!std::regex_search(value, it->second)) report(node, path, "Value does not match the required pattern.");
            }
            const auto type = rule["type"];
            long long number = 0;
            if (type && type.IsScalar() && type.Scalar() == "integer" && integer_value(value, number)) {
                const auto minimum = rule["minimum"];
                const auto maximum = rule["maximum"];
                if (minimum && number < minimum.as<long long>()) report(node, path, "Value is below the minimum.");
                if (maximum && number > maximum.as<long long>()) report(node, path, "Value exceeds the maximum.");
            }
            const auto format = rule["format"];
            if (format && format.Scalar() == "date") {
                int year = 0, month = 0, day = 0;
                const auto parse = [](std::string_view part, int& out) {
                    const auto result = std::from_chars(part.data(), part.data() + part.size(), out);
                    return result.ec == std::errc{} && result.ptr == part.data() + part.size();
                };
                const bool valid = value.size() == 10 && value[4] == '-' && value[7] == '-' &&
                    parse(std::string_view(value).substr(0, 4), year) &&
                    parse(std::string_view(value).substr(5, 2), month) &&
                    parse(std::string_view(value).substr(8, 2), day) &&
                    std::chrono::year_month_day{std::chrono::year{year},
                        std::chrono::month{static_cast<unsigned>(month)},
                        std::chrono::day{static_cast<unsigned>(day)}}.ok();
                if (!valid) report(node, path, "Expected a valid YYYY-MM-DD date.");
            }
        }
    }

    YAML::Node schema_;
    std::filesystem::path source_;
    std::vector<Diagnostic> diagnostics_;
    std::map<std::string, std::regex> patterns_;
};
}

std::vector<Diagnostic> validate_schema_128(const YAML::Node& document, std::string_view type,
                                             const std::filesystem::path& source) {
    return SchemaValidator(schema_for(type), source).run(document);
}

} // namespace release_guard
