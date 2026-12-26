#include "release_guard/cli.hpp"
#include "release_guard/yaml_loader.hpp"
#include "release_guard/validator.hpp"

#include <ostream>

namespace release_guard {
namespace {
void print_help(std::ostream& output) {
    output << "Usage: release-guard [--help | --version | validate FILE]\n"
              "  --help     Show this help\n"
              "  --version  Show the version\n"
              "  validate FILE  Validate a supported singleton manifest\n";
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
