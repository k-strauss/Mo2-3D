#pragma once

#include "mo2/compiler/ast.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace mo2::compiler {

enum class IrOpcode {
    LoadConstant,
    LoadVariable,
    StoreVariable,
    UnaryOperator,
    BinaryOperator,
    CallFunction,
    CallProcedure,
    BeginFunction,
    EndFunction,
    BeginControl,
    EndControl,
    EvaluateExpression
};

struct IrInstruction {
    IrOpcode opcode{IrOpcode::EvaluateExpression};
    std::string result;
    std::vector<std::string> operands;
    SourceLocation location{};
};

struct IrModule {
    std::vector<IrInstruction> instructions;
    bool valid{false};
};

class IrBuilder {
public:
    // Lowers the currently supported AST subset to a linear, stack-oriented IR.
    IrModule lower(const Ast& ast, std::vector<Diagnostic>& diagnostics) const;
};

std::string_view to_string(IrOpcode opcode) noexcept;

} // namespace mo2::compiler
