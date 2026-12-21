#include "mo2/compiler/ast.hpp"

#include <utility>

namespace mo2::compiler {
namespace {
class Builder {
public:
    Builder(const std::vector<Token>& tokens, std::vector<Diagnostic>& diagnostics)
        : tokens_(tokens), diagnostics_(diagnostics) {}

    Ast run() {
        Ast ast;
        ast.root = node(AstNodeKind::Program, "program", current().location);
        while (!at(TokenKind::EndOfFile) && !failed_) {
            if (at(TokenKind::RightBrace)) {
                error("A0001", "unexpected closing brace");
                break;
            }
            ast.root->children.push_back(statement());
        }
        ast.valid = !failed_;
        ast.node_count = count(*ast.root);
        return ast;
    }

private:
    const Token& current() const { return tokens_[index_ < tokens_.size() ? index_ : tokens_.size()-1]; }
    bool at(TokenKind kind) const { return current().kind == kind; }
    const Token& take() { const auto& t=current(); if (index_+1<tokens_.size()) ++index_; return t; }
    bool accept(TokenKind kind) { if (!at(kind)) return false; take(); return true; }
    std::unique_ptr<AstNode> node(AstNodeKind kind, std::string value, SourceLocation loc) {
        auto n=std::make_unique<AstNode>(); n->kind=kind; n->value=std::move(value); n->location=loc; return n;
    }
    void error(std::string code, std::string message) {
        diagnostics_.push_back(Diagnostic{DiagnosticSeverity::Error,std::move(code),
            std::move(message),current().location}); failed_=true;
    }
    std::size_t count(const AstNode& n) const {
        std::size_t total=1; for (const auto& child:n.children) total+=count(*child); return total;
    }
    std::unique_ptr<AstNode> token_node(const Token& t) {
        AstNodeKind kind=AstNodeKind::Punctuation;
        switch(t.kind) {
            case TokenKind::Identifier: kind=AstNodeKind::Identifier; break;
            case TokenKind::Number: kind=AstNodeKind::NumberLiteral; break;
            case TokenKind::String: kind=AstNodeKind::StringLiteral; break;
            case TokenKind::Dollar: kind=AstNodeKind::VariableReference; break;
            case TokenKind::Plus: case TokenKind::Minus: case TokenKind::Star:
            case TokenKind::Slash: case TokenKind::Percent: case TokenKind::Assign:
            case TokenKind::Equal: case TokenKind::NotEqual: case TokenKind::Less:
            case TokenKind::LessEqual: case TokenKind::Greater: case TokenKind::GreaterEqual:
            case TokenKind::ShiftLeft: case TokenKind::LogicalAnd: case TokenKind::LogicalOr:
            case TokenKind::Bang: kind=AstNodeKind::Operator; break;
            default: break;
        }
        auto n=node(kind,t.lexeme,t.location);
        if(t.kind==TokenKind::Dollar && at(TokenKind::Identifier)) {
            const auto name=take();
            n->value += name.lexeme;
            n->location.length += name.location.length;
        }
        return n;
    }
    std::unique_ptr<AstNode> statement() {
        const auto start=current();
        AstNodeKind kind=AstNodeKind::ExpressionStatement;
        if(at(TokenKind::Bang)) kind=AstNodeKind::FunctionDefinition;
        else if(at(TokenKind::Identifier) && index_+1<tokens_.size() &&
                tokens_[index_+1].kind==TokenKind::Colon) {
            const auto& name=current().lexeme;
            kind=(name=="if" || name=="else" || name=="while" || name=="for")
                ? AstNodeKind::ControlStatement : AstNodeKind::ProcedureCommand;
        } else if(at(TokenKind::Identifier) && index_+1<tokens_.size() &&
                  tokens_[index_+1].kind==TokenKind::ShiftLeft)
            kind=AstNodeKind::VariableAssignment;
        auto result=node(kind,start.lexeme,start.location);
        while(!at(TokenKind::EndOfFile) && !at(TokenKind::RightBrace) && !failed_) {
            if(at(TokenKind::LeftBrace)) {
                result->children.push_back(block());
                return result;
            }
            if(accept(TokenKind::Semicolon)) return result;
            if(at(TokenKind::LeftParen) || at(TokenKind::LeftBracket)) {
                const auto open=take();
                const auto close=open.kind==TokenKind::LeftParen?TokenKind::RightParen:TokenKind::RightBracket;
                auto group=node(AstNodeKind::Group,open.lexeme,open.location);
                while(!at(TokenKind::EndOfFile) && !at(close) && !failed_) {
                    if(at(TokenKind::LeftParen) || at(TokenKind::LeftBracket)) {
                        const auto nested=take();
                        const auto nested_close=nested.kind==TokenKind::LeftParen?TokenKind::RightParen:TokenKind::RightBracket;
                        auto inner=node(AstNodeKind::Group,nested.lexeme,nested.location);
                        while(!at(TokenKind::EndOfFile) && !at(nested_close) && !failed_)
                            inner->children.push_back(token_node(take()));
                        if(!accept(nested_close)) error("A0002","unclosed nested expression group");
                        group->children.push_back(std::move(inner));
                    } else group->children.push_back(token_node(take()));
                }
                if(!accept(close)) error("A0003","unclosed expression group");
                result->children.push_back(std::move(group));
            } else {
                result->children.push_back(token_node(take()));
            }
        }
        if(at(TokenKind::RightBrace)) {
            if(!result->children.empty()) error("A0004","missing ';' before closing block");
            else error("A0005","empty statement before closing block");
        } else if(at(TokenKind::EndOfFile) && !result->children.empty())
            error("A0006","statement is missing its terminator");
        return result;
    }
    std::unique_ptr<AstNode> block() {
        const auto open=take();
        auto result=node(AstNodeKind::Block,"{}",open.location);
        while(!at(TokenKind::EndOfFile) && !at(TokenKind::RightBrace) && !failed_)
            result->children.push_back(statement());
        if(!accept(TokenKind::RightBrace)) error("A0007","unclosed block");
        return result;
    }

    const std::vector<Token>& tokens_;
    std::vector<Diagnostic>& diagnostics_;
    std::size_t index_{0};
    bool failed_{false};
};
} // namespace

Ast AstBuilder::build(const CompilerContext& context, SourceFileId source_id,
                      std::vector<Diagnostic>& diagnostics) const {
    if(!context.find_source(source_id)) {
        diagnostics.push_back(Diagnostic{DiagnosticSeverity::Error,"A0000",
            "unknown source file identifier",SourceLocation{source_id,0,0,1,1}});
        return {};
    }
    std::vector<Diagnostic> lexical;
    const auto tokens=Lexer{}.tokenize(context,source_id,lexical);
    diagnostics.insert(diagnostics.end(),lexical.begin(),lexical.end());
    if(!lexical.empty()) return {};
    return Builder(tokens,diagnostics).run();
}

std::string_view to_string(AstNodeKind kind) noexcept {
    switch(kind) {
        case AstNodeKind::Program: return "Program";
        case AstNodeKind::Block: return "Block";
        case AstNodeKind::VariableAssignment: return "VariableAssignment";
        case AstNodeKind::FunctionDefinition: return "FunctionDefinition";
        case AstNodeKind::ProcedureCommand: return "ProcedureCommand";
        case AstNodeKind::ControlStatement: return "ControlStatement";
        case AstNodeKind::ExpressionStatement: return "ExpressionStatement";
        case AstNodeKind::Identifier: return "Identifier";
        case AstNodeKind::VariableReference: return "VariableReference";
        case AstNodeKind::NumberLiteral: return "NumberLiteral";
        case AstNodeKind::StringLiteral: return "StringLiteral";
        case AstNodeKind::Operator: return "Operator";
        case AstNodeKind::Punctuation: return "Punctuation";
        case AstNodeKind::Group: return "Group";
    }
    return "Unknown";
}
} // namespace mo2::compiler
