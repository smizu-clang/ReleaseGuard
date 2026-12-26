#include "release_guard/validator.hpp"
#include "release_guard/schema_validator.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace release_guard {
namespace {
class Validator {
public:
    explicit Validator(const std::filesystem::path& source) : source_(source) {}

    std::vector<Diagnostic> run(const YAML::Node& root) {
        if (!root.IsMap()) {
            error(root, "Expected a manifest mapping.");
            return std::move(diagnostics_);
        }
        for (const auto& key : {"PackageIdentifier", "PackageVersion", "PackageLocale",
                                "Publisher", "PackageName", "License", "ShortDescription",
                                "ManifestType", "ManifestVersion"}) {
            required_scalar(root, key);
        }
        const auto type = root["ManifestType"];
        if (type && type.IsScalar() && type.Scalar() != "singleton") {
            error(type, "This validator currently supports only ManifestType: singleton.");
        }
        const auto version = root["ManifestVersion"];
        if (version && version.IsScalar() && version.Scalar() != "1.10.0") {
            error(version, "Unsupported ManifestVersion. Supported versions are 1.10.0 and 1.28.0.");
        }
        const auto id = root["PackageIdentifier"];
        if (id && id.IsScalar()) {
            const auto& value = id.Scalar();
            bool valid = value.size() <= 128;
            std::size_t start = 0;
            unsigned parts = 0;
            while (start <= value.size()) {
                const auto end = value.find('.', start);
                const auto length = (end == std::string::npos ? value.size() : end) - start;
                if (length == 0 || length > 32) valid = false;
                ++parts;
                if (end == std::string::npos) break;
                start = end + 1;
            }
            if (parts < 2 || parts > 8 || value.find_first_of(" \\/:*?\"<>|\t\r\n") != std::string::npos) valid = false;
            if (!valid) error(id, "PackageIdentifier must contain 2 to 8 valid dot-separated parts.");
        }
        validate_installers(root, true);
        return std::move(diagnostics_);
    }

    void validate_installers(const YAML::Node& root, bool singleton) {
        const auto installers = root["Installers"];
        if (!installers || !installers.IsSequence() || installers.size() == 0 ||
            installers.size() > (singleton ? 1u : 1024u)) {
            error(installers ? installers : root, singleton
                ? "Singleton Installers must contain exactly one entry."
                : "Installers must contain 1 to 1024 entries.");
            return;
        }
        for (const auto& installer : installers) {
            if (!installer.IsMap()) {
                error(installer, "Installer must be a mapping.");
                continue;
            }

            for (const auto& key : {"Architecture", "InstallerUrl", "InstallerSha256"}) {
                required_scalar(installer, key);
            }
            const auto hash = installer["InstallerSha256"];
            if (hash && hash.IsScalar()) {
                const auto& value = hash.Scalar();
                if (value.size() != 64 || !std::all_of(value.begin(), value.end(), [](unsigned char c) {
                        return std::isxdigit(c) != 0;
                    })) {
                    error(hash, "InstallerSha256 must contain 64 hexadecimal characters.");
                }
            }
            const auto url = installer["InstallerUrl"];
            if (url && url.IsScalar()) {
                auto value = url.Scalar();
                std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                if (!(value.starts_with("https://") && value.size() > 8) &&
                    !(value.starts_with("http://") && value.size() > 7)) {
                    error(url, "InstallerUrl must start with http:// or https:// and contain a host.");
                }
            }
            const auto arch = installer["Architecture"];
            constexpr std::array<std::string_view, 5> values{"x86", "x64", "arm", "arm64", "neutral"};
            if (arch && arch.IsScalar() &&
                std::find(values.begin(), values.end(), arch.Scalar()) == values.end()) {
                error(arch, "Architecture must be x86, x64, arm, arm64, or neutral.");
            }
        }
    }

    void require_fields(const YAML::Node& root, std::initializer_list<const char*> fields) {
        for (const auto key : fields) required_scalar(root, key);
    }

    void report(const YAML::Node& node, std::string message) {
        error(node, std::move(message));
    }

    std::vector<Diagnostic> finish() { return std::move(diagnostics_); }

private:
    void required_scalar(const YAML::Node& parent, const char* key) {
        const auto node = parent[key];
        if (!node || !node.IsScalar() || node.Scalar().empty()) {
            error(node ? node : parent, std::string(key) + " is required and must be a non-empty scalar.");
        }
    }

    void error(const YAML::Node& node, std::string message) {
        const auto mark = node.Mark();
        diagnostics_.push_back({Severity::error, "RG200", source_,
            mark.line >= 0 ? static_cast<std::size_t>(mark.line) + 1 : 0,
            mark.column >= 0 ? static_cast<std::size_t>(mark.column) + 1 : 0,
            std::move(message)});
    }

    std::filesystem::path source_;
    std::vector<Diagnostic> diagnostics_;
};
}

std::vector<Diagnostic> validate_singleton(const YAML::Node& document,
                                           const std::filesystem::path& source) {
    if (document.IsMap()) {
        const auto version = document["ManifestVersion"];
        if (version && version.IsScalar() && version.Scalar() == "1.28.0")
            return validate_schema_128(document, "singleton", source);
    }
    return Validator(source).run(document);
}

std::vector<Diagnostic> validate_manifest_set(const std::vector<ManifestDocument>& documents) {
    std::vector<Diagnostic> diagnostics;
    std::size_t versions = 0, installers = 0, defaults = 0;
    std::string identifier, package_version, default_locale, manifest_version;
    std::vector<std::pair<std::string, const ManifestDocument*>> locales;
    for (const auto& document : documents) {
        const auto& root = document.root;
        Validator validator(document.source);
        if (!root.IsMap()) {
            validator.report(root, "Expected a manifest mapping.");
        } else {
            const auto scalar = [&root](const char* key) -> std::string {
                const auto value = root[key];
                return value && value.IsScalar() ? value.Scalar() : "";
            };
            const auto schema_version = scalar("ManifestVersion");
            const bool modern = schema_version == "1.28.0";
            const auto type = scalar("ManifestType");
            if (modern) {
                auto schema_errors = validate_schema_128(root, type, document.source);
                diagnostics.insert(diagnostics.end(), schema_errors.begin(), schema_errors.end());
            } else {
                validator.require_fields(root, {"PackageIdentifier", "PackageVersion", "ManifestType", "ManifestVersion"});
            }
            if (manifest_version.empty()) manifest_version = schema_version;
            if (!schema_version.empty() && schema_version != manifest_version)
                validator.report(root, "ManifestVersion differs across files.");
            const auto id = scalar("PackageIdentifier");
            const auto version = scalar("PackageVersion");
            if (identifier.empty()) identifier = id;
            if (package_version.empty()) package_version = version;
            if (!id.empty() && id != identifier) validator.report(root["PackageIdentifier"], "PackageIdentifier differs across files.");
            if (!version.empty() && version != package_version) validator.report(root["PackageVersion"], "PackageVersion differs across files.");
            if (!modern && schema_version != "1.10.0")
                validator.report(root, "Supported ManifestVersion values are 1.10.0 and 1.28.0.");
            if (type == "version") {
                ++versions;
                if (!modern) validator.require_fields(root, {"DefaultLocale"});
                default_locale = scalar("DefaultLocale");
            } else if (type == "installer") {
                ++installers;
                if (!modern) validator.validate_installers(root, false);
            } else if (type == "defaultLocale" || type == "locale") {
                if (!modern) validator.require_fields(root, {"PackageLocale"});
                const auto locale = scalar("PackageLocale");
                locales.emplace_back(locale, &document);
                if (type == "defaultLocale") {
                    ++defaults;
                    if (!modern) validator.require_fields(root, {"Publisher", "PackageName", "License", "ShortDescription"});
                }
            } else {
                validator.report(root, "Expected version, installer, defaultLocale, or locale ManifestType.");
            }
        }
        auto current = validator.finish();
        diagnostics.insert(diagnostics.end(), current.begin(), current.end());
    }
    if (versions != 1 || installers != 1 || defaults != 1) {
        diagnostics.push_back({Severity::error, "RG201", {}, 0, 0,
            "A manifest directory must contain exactly one version, installer, and defaultLocale file."});
    }
    std::vector<std::string> seen;
    for (const auto& [locale, document] : locales) {
        if (locale.empty()) continue;
        const bool is_default = document->root["ManifestType"].Scalar() == "defaultLocale";
        if (is_default) {
            if (locale != default_locale) diagnostics.push_back({Severity::error, "RG201", document->source, 0, 0,
                "DefaultLocale must match the default locale file's PackageLocale."});
        }
        if (std::find(seen.begin(), seen.end(), locale) != seen.end()) {
            diagnostics.push_back({Severity::error, "RG201", document->source, 0, 0, "Duplicate PackageLocale."});
        }
        seen.push_back(locale);
    }
    return diagnostics;
}

} // namespace release_guard
