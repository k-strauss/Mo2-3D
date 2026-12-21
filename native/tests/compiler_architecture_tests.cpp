#include "mo2/compiler/compiler_context.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

int main() {
    using namespace mo2::compiler;

    CompilerOptions options;
    options.target_triple = "x86_64-unknown-linux-gnu";
    options.maximum_errors = 2;
    CompilerContext context(options);

    const auto first = context.add_source("main.mo2", "score << 10;\nshow($score);");
    const auto second = context.add_source("player.mo2", "life << 100;");
    assert(first != 0 && second > first);
    assert(context.sources().size() == 2);
    assert(context.find_source(first) != nullptr);
    assert(context.find_source(first)->name == "main.mo2");
    assert(context.find_source(9999) == nullptr);

    context.report({DiagnosticSeverity::Warning, "W0001", "unused value",
                    SourceLocation{first, 0, 5, 1, 1}});
    assert(!context.has_errors());
    assert(context.diagnostics().size() == 1);

    context.report({DiagnosticSeverity::Error, "E0001", "unknown variable",
                    SourceLocation{first, 10, 5, 2, 1}});
    assert(context.has_errors());
    assert(!context.error_limit_reached());

    context.report({DiagnosticSeverity::Fatal, "E0002", "compilation stopped",
                    SourceLocation{second, 0, 4, 1, 1}});
    assert(context.error_limit_reached());
    context.report({DiagnosticSeverity::Error, "E0003", "suppressed",
                    SourceLocation{second, 5, 2, 1, 6}});
    assert(context.diagnostics().size() == 3);

    context.clear_diagnostics();
    assert(context.diagnostics().empty() && !context.has_errors());

    options.warnings_as_errors = true;
    context.set_options(options);
    context.report({DiagnosticSeverity::Warning, "W0002", "treated as error", {}});
    assert(context.has_errors());
    assert(context.diagnostics().back().severity == DiagnosticSeverity::Error);

    assert(to_string(DiagnosticSeverity::Warning) == "warning");
    assert(to_string(OptimizationLevel::Performance) == "performance");

    bool rejected = false;
    try {
        CompilerOptions invalid;
        invalid.maximum_errors = 0;
        CompilerContext invalid_context(invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    return 0;
}
