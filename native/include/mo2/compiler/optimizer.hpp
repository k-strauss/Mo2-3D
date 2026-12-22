#pragma once

#include "mo2/compiler/ir.hpp"

#include <cstddef>
#include <string>

namespace mo2::compiler {

enum class OptimizationLevel { None, Basic };

struct OptimizationOptions {
    OptimizationLevel level{OptimizationLevel::Basic};
    bool fold_constants{true};
};

struct OptimizationReport {
    std::size_t instructions_before{0};
    std::size_t instructions_after{0};
    std::size_t constants_folded{0};
    std::size_t instructions_removed{0};
    bool success{false};
};

struct OptimizationResult {
    IrModule module;
    OptimizationReport report;
};

class IrOptimizer {
public:
    OptimizationResult optimize(const IrModule& input,
                               const OptimizationOptions& options = {}) const;
};

std::string to_string(OptimizationLevel level);

} // namespace mo2::compiler
