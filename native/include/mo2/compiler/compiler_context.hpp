#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mo2::compiler {

using SourceFileId = std::uint32_t;

enum class DiagnosticSeverity { Note, Warning, Error, Fatal };
enum class OptimizationLevel { None, Debug, Balanced, Performance };

struct SourceLocation {
    SourceFileId file_id{0};
    std::size_t offset{0};
    std::size_t length{0};
    std::uint32_t line{1};
    std::uint32_t column{1};
};

struct SourceFile {
    SourceFileId id{0};
    std::string name;
    std::string contents;
};

struct Diagnostic {
    DiagnosticSeverity severity{DiagnosticSeverity::Error};
    std::string code;
    std::string message;
    SourceLocation location{};
};

struct CompilerOptions {
    OptimizationLevel optimization{OptimizationLevel::Debug};
    std::string target_triple;
    bool warnings_as_errors{false};
    std::size_t maximum_errors{100};
};

class CompilerContext {
public:
    explicit CompilerContext(CompilerOptions options = {});

    SourceFileId add_source(std::string name, std::string contents);
    const SourceFile* find_source(SourceFileId id) const noexcept;
    const std::vector<SourceFile>& sources() const noexcept;

    void report(Diagnostic diagnostic);
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    bool has_errors() const noexcept;
    bool error_limit_reached() const noexcept;
    void clear_diagnostics() noexcept;

    const CompilerOptions& options() const noexcept;
    void set_options(CompilerOptions options);

private:
    CompilerOptions options_;
    std::vector<SourceFile> sources_;
    std::vector<Diagnostic> diagnostics_;
    SourceFileId next_source_id_{1};
    std::size_t error_count_{0};
};

std::string_view to_string(DiagnosticSeverity severity) noexcept;
std::string_view to_string(OptimizationLevel level) noexcept;

} // namespace mo2::compiler
