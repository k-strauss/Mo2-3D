#pragma once

#include "mo2/compiler/llvm_codegen.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace mo2::compiler {

struct NativeCompileOptions {
    std::string clang_executable{"clang"};
    std::filesystem::path output_path;
    std::filesystem::path llvm_ir_path;
    std::string target_triple;
    int optimization_level{0}; // 0..3
    std::vector<std::filesystem::path> link_inputs;
    std::vector<std::string> additional_arguments;
};

struct NativeCompileResult {
    bool success{false};
    int exit_code{-1};
    std::filesystem::path llvm_ir_path;
    std::filesystem::path output_path;
    std::vector<Diagnostic> diagnostics;
};

class NativeCompiler {
public:
    // Generates LLVM IR and invokes clang directly (without a shell) to create
    // a native executable. The caller supplies any engine libraries to link.
    NativeCompileResult compile(const IrModule& module,
                                const NativeCompileOptions& options) const;
};

} // namespace mo2::compiler
