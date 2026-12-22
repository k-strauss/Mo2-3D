#pragma once

#include "mo2/compiler/ir.hpp"

#include <string>
#include <vector>

namespace mo2::compiler {

struct LlvmCodegenOptions {
    std::string module_name{"mo2_module"};
    std::string target_triple;
};

struct LlvmCodegenResult {
    std::string ir_text;
    std::vector<Diagnostic> diagnostics;
    bool success{false};
};

class LlvmCodeGenerator {
public:
    // Emits textual LLVM IR for the currently supported numeric, linear IR subset.
    // It does not invoke LLVM's optimizer, assembler, linker, or machine-code backend.
    LlvmCodegenResult generate(const IrModule& module,
                               const LlvmCodegenOptions& options = {}) const;
};

} // namespace mo2::compiler
