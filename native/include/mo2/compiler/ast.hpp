#pragma once

#include "mo2/compiler/compiler_context.hpp"
#include "mo2/compiler/lexer.hpp"

#include <memory>
#include <string>
#include <vector>

namespace mo2::compiler {

enum class AstNodeKind {
    Program, Block, VariableAssignment, FunctionDefinition, ProcedureCommand,
    ControlStatement, ExpressionStatement, Identifier, VariableReference,
    NumberLiteral, StringLiteral, Operator, Punctuation, Group
};

struct AstNode {
    AstNodeKind kind{AstNodeKind::Program};
    std::string value;
    SourceLocation location{};
    std::vector<std::unique_ptr<AstNode>> children;
};

struct Ast {
    std::unique_ptr<AstNode> root;
    bool valid{false};
    std::size_t node_count{0};
};

class AstBuilder {
public:
    // Builds a structural AST from the source tokens. Diagnostics are appended.
    Ast build(const CompilerContext& context, SourceFileId source_id,
              std::vector<Diagnostic>& diagnostics) const;
};

std::string_view to_string(AstNodeKind kind) noexcept;

} // namespace mo2::compiler
