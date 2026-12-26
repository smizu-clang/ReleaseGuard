#include "release_guard/cli.hpp"
#include "release_guard/yaml_loader.hpp"
#include "release_guard/validator.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

namespace release_guard {
namespace {
void print_help(std::ostream& output) {
    output << "Usage: release-guard [--help | --version | validate FILE_OR_DIRECTORY]\n"
              "  --help     Show this help\n"
              "  --version  Show the version\n"
              "  validate PATH  Validate a manifest file or directory\n"
              "Supported manifest versions: 1.28.0 and 1.10.0 (partial checks).\n";
}
}

int run_cli(std::span<const std::string_view> arguments,
            std::ostream& output, std::ostream& errors) {
    if (arguments.empty() || (arguments.size() == 1 && arguments[0] == "--help")) {
        print_help(output);
        return 0;
    }
    if (arguments.size() == 1 && arguments[0] == "--version") {
        output << "release-guard " << RELEASE_GUARD_VERSION << '\n';
        return 0;
    }
    if (arguments.size() == 2 && arguments[0] == "validate") {
        const std::filesystem::path path(arguments[1]);
        std::error_code status_error;
        if (std::filesystem::is_directory(path, status_error)) {
            std::vector<std::filesystem::path> files;
            std::error_code iteration_error;
            std::filesystem::directory_iterator it(path, iteration_error), end;
            while (!iteration_error && it != end) {
                auto extension = it->path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                if (extension == ".yaml" || extension == ".yml") files.push_back(it->path());
                it.increment(iteration_error);
            }
            if (iteration_error) {
                errors << "Could not read manifest directory.\n";
                return 2;
            }
            std::sort(files.begin(), files.end());
            std::vector<ManifestDocument> documents;
            int status = 0;
            for (const auto& file : files) {
                auto loaded = load_yaml(file);
                if (!loaded.succeeded()) {
                    for (const auto& diagnostic : loaded.diagnostics) print_diagnostic(errors, diagnostic);
                    if (!loaded.diagnostics.empty() && loaded.diagnostics.front().code == "RG103") status = 2;
                    else if (status == 0) status = 1;
                } else {
                    documents.push_back({file, *loaded.document});
                }
            }
            if (status != 0) return status;
            const auto diagnostics = validate_manifest_set(documents);
            for (const auto& diagnostic : diagnostics) print_diagnostic(errors, diagnostic);
            if (!diagnostics.empty()) return 1;
            output << "Manifest directory passed the supported checks.\n";
            return 0;
        }
        const auto loaded = load_yaml(path);
        if (!loaded.succeeded()) {
            for (const auto& diagnostic : loaded.diagnostics) print_diagnostic(errors, diagnostic);
            return !loaded.diagnostics.empty() && loaded.diagnostics.front().code == "RG103" ? 2 : 1;
        }
        const auto diagnostics = validate_singleton(*loaded.document, path);
        for (const auto& diagnostic : diagnostics) print_diagnostic(errors, diagnostic);
        if (!diagnostics.empty()) return 1;
        output << "Manifest passed the supported singleton checks.\n";
        return 0;
    }
    errors << "Invalid arguments. Use --help for usage.\n";
    return 2;
}

} // namespace release_guard
