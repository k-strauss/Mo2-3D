#pragma once

#include "mo2/compiler/ast.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace mo2::compiler {

enum class ValueType { Unknown, Void, Boolean, Integer, Float, String };

struct SymbolInfo {
    std::string name;
    ValueType type{ValueType::Unknown};
    SourceLocation declaration{};
};

struct TypeCheckResult {
    bool success{false};
    std::size_t checked_assignments{0};
    std::size_t checked_references{0};
    std::vector<SymbolInfo> symbols;
};

class TypeChecker {
public:
    // Checks the currently supported expression subset and tracks assignment types.
    // The AST must be structurally valid. Diagnostics are appended to the supplied list.
    TypeCheckResult check(const Ast& ast, std::vector<Diagnostic>& diagnostics) const;
};

std::string_view to_string(ValueType type) noexcept;

} // namespace mo2::compiler
