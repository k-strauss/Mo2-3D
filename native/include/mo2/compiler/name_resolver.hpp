#pragma once
#include "mo2/compiler/ast.hpp"
#include <string>
#include <vector>
namespace mo2::compiler {
enum class SymbolKind { Variable, Function };
struct ResolvedSymbol { std::string name; SymbolKind kind{SymbolKind::Variable}; SourceLocation declaration{}; std::size_t scope_depth{0}; };
struct NameResolutionResult {
 bool success{false}; std::size_t declared_variables{0}; std::size_t declared_functions{0};
 std::size_t resolved_variable_references{0}; std::size_t resolved_function_calls{0};
 std::vector<ResolvedSymbol> symbols;
};
class NameResolver {
public:
 NameResolutionResult resolve(const Ast& ast, std::vector<Diagnostic>& diagnostics) const;
};
std::string_view to_string(SymbolKind kind) noexcept;
} // namespace mo2::compiler
