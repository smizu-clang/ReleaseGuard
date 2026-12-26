#include "release_guard/validator.hpp"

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
            error(version, "Unsupported ManifestVersion. Supported version is 1.10.0.");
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
        const auto installers = root["Installers"];
        if (!installers || !installers.IsSequence() || installers.size() != 1) {
            error(installers ? installers : root, "Singleton Installers must contain exactly one entry.");
        } else if (!installers[0].IsMap()) {
            error(installers[0], "Installer must be a mapping.");
        } else {
            const auto installer = installers[0];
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
        return std::move(diagnostics_);
    }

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
    return Validator(source).run(document);
}

} // namespace release_guard
