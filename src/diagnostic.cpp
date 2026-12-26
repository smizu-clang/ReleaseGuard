#include "release_guard/diagnostic.hpp"

namespace release_guard {

void print_diagnostic(std::ostream& output, const Diagnostic& diagnostic) {
    if (!diagnostic.source.empty()) {
        output << diagnostic.source.string();
        if (diagnostic.line != 0) {
            output << ':' << diagnostic.line;
            if (diagnostic.column != 0) {
                output << ':' << diagnostic.column;
            }
        }
        output << ": ";
    }
    output << (diagnostic.severity == Severity::error ? "error" : "warning")
           << ' ' << diagnostic.code << ": " << diagnostic.message << '\n';
}

} // namespace release_guard
