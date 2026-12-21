#include "mo2/compiler/compiler_context.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace mo2::compiler {

CompilerContext::CompilerContext(CompilerOptions options)
    : options_(std::move(options)) {
    if (options_.maximum_errors == 0) {
        throw std::invalid_argument("maximum_errors must be greater than zero");
    }
}

SourceFileId CompilerContext::add_source(std::string name, std::string contents) {
    if (name.empty()) {
        throw std::invalid_argument("source name must not be empty");
    }
    if (next_source_id_ == 0 || next_source_id_ == std::numeric_limits<SourceFileId>::max()) {
        throw std::overflow_error("source file identifier space exhausted");
    }
    const auto id = next_source_id_++;
    sources_.push_back(SourceFile{id, std::move(name), std::move(contents)});
    return id;
}

const SourceFile* CompilerContext::find_source(SourceFileId id) const noexcept {
    const auto found = std::find_if(sources_.begin(), sources_.end(),
        [id](const SourceFile& source) { return source.id == id; });
    return found == sources_.end() ? nullptr : &*found;
}

const std::vector<SourceFile>& CompilerContext::sources() const noexcept {
    return sources_;
}

void CompilerContext::report(Diagnostic diagnostic) {
    if (diagnostic.severity == DiagnosticSeverity::Warning && options_.warnings_as_errors) {
        diagnostic.severity = DiagnosticSeverity::Error;
    }
    if (diagnostic.severity == DiagnosticSeverity::Error ||
        diagnostic.severity == DiagnosticSeverity::Fatal) {
        if (error_count_ >= options_.maximum_errors) {
            return;
        }
        ++error_count_;
    }
    diagnostics_.push_back(std::move(diagnostic));
}

const std::vector<Diagnostic>& CompilerContext::diagnostics() const noexcept {
    return diagnostics_;
}

bool CompilerContext::has_errors() const noexcept {
    return error_count_ != 0;
}

bool CompilerContext::error_limit_reached() const noexcept {
    return error_count_ >= options_.maximum_errors;
}

void CompilerContext::clear_diagnostics() noexcept {
    diagnostics_.clear();
    error_count_ = 0;
}

const CompilerOptions& CompilerContext::options() const noexcept {
    return options_;
}

void CompilerContext::set_options(CompilerOptions options) {
    if (options.maximum_errors == 0) {
        throw std::invalid_argument("maximum_errors must be greater than zero");
    }
    options_ = std::move(options);
    error_count_ = 0;
    for (auto& diagnostic : diagnostics_) {
        if (diagnostic.severity == DiagnosticSeverity::Fatal ||
            diagnostic.severity == DiagnosticSeverity::Error) {
            ++error_count_;
        } else if (diagnostic.severity == DiagnosticSeverity::Warning &&
                   options_.warnings_as_errors) {
            diagnostic.severity = DiagnosticSeverity::Error;
            ++error_count_;
        }
    }
}

std::string_view to_string(DiagnosticSeverity severity) noexcept {
    switch (severity) {
    case DiagnosticSeverity::Note: return "note";
    case DiagnosticSeverity::Warning: return "warning";
    case DiagnosticSeverity::Error: return "error";
    case DiagnosticSeverity::Fatal: return "fatal";
    }
    return "unknown";
}

std::string_view to_string(OptimizationLevel level) noexcept {
    switch (level) {
    case OptimizationLevel::None: return "none";
    case OptimizationLevel::Debug: return "debug";
    case OptimizationLevel::Balanced: return "balanced";
    case OptimizationLevel::Performance: return "performance";
    }
    return "unknown";
}

} // namespace mo2::compiler
