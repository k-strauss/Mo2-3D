#pragma once

#include "mo2/compiler/compiler_context.hpp"
#include "mo2/compiler/lexer.hpp"

#include <vector>

namespace mo2::compiler {

struct ParseResult {
    bool success{false};
    std::size_t statement_count{0};
    std::size_t block_count{0};
};

class Parser {
public:
    // Performs structural syntax validation on the documented Mo2-3D statement forms.
    // Detailed expression trees and semantic checks are implemented in later phases.
    ParseResult parse(const CompilerContext& context, SourceFileId source_id,
                      std::vector<Diagnostic>& diagnostics) const;
};

} // namespace mo2::compiler
