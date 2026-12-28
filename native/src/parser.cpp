#include "mo2/compiler/parser.hpp"

#include <string>

namespace mo2::compiler {
namespace {
class SyntaxParser {
public:
    SyntaxParser(const std::vector<Token>& tokens, std::vector<Diagnostic>& diagnostics)
        : tokens_(tokens), diagnostics_(diagnostics) {}

    ParseResult run() {
        while (!at(TokenKind::EndOfFile) && !failed_) {
            if (at(TokenKind::RightBrace)) {
                report("P0001", "unexpected closing brace");
                break;
            }
            parse_statement();
        }
        result_.success = !failed_;
        return result_;
    }

private:
    const Token& current() const { return tokens_[index_ < tokens_.size() ? index_ : tokens_.size()-1]; }
    bool at(TokenKind kind) const { return current().kind == kind; }
    const Token& advance() { const auto& t=current(); if (index_+1<tokens_.size()) ++index_; return t; }
    bool accept(TokenKind kind) { if (!at(kind)) return false; advance(); return true; }
    void report(std::string code, std::string message) {
        diagnostics_.push_back(Diagnostic{DiagnosticSeverity::Error, std::move(code),
            std::move(message), current().location});
        failed_=true;
    }
    void parse_statement() {
        if (at(TokenKind::Semicolon)) { advance(); return; }
        const auto start=index_;
        bool function_definition=false;
        if (accept(TokenKind::Bang)) {
            function_definition=true;
            if (!accept(TokenKind::Identifier) || !accept(TokenKind::Colon) ||
                !accept(TokenKind::LeftBrace)) {
                report("P0002", "expected '!name : { ... }' for a function definition");
                return;
            }
            ++result_.statement_count;
            parse_block();
            return;
        }

        int parens=0, brackets=0;
        bool has_content=false, has_colon=false, has_shift=false;
        while (!at(TokenKind::EndOfFile)) {
            if (at(TokenKind::LeftBrace) && parens==0 && brackets==0) {
                const bool is_else_block =
                    (index_ - start == 1 && tokens_[start].kind == TokenKind::Identifier &&
                     tokens_[start].lexeme == "else");
                if (!has_content || (!has_colon && !is_else_block)) {
                    report("P0003", "a block must follow a control or function declaration");
                    return;
                }
                advance();
                ++result_.statement_count;
                parse_block();
                return;
            }
            if (at(TokenKind::RightBrace) && parens==0 && brackets==0) break;
            if (at(TokenKind::Semicolon) && parens==0 && brackets==0) {
                advance();
                if (!has_content) report("P0004", "empty statement");
                else if (index_ - start == 2 && tokens_[start].kind == TokenKind::ShiftLeft)
                    report("P0005", "variable assignment requires a name and a value");
                else ++result_.statement_count;
                return;
            }
            if (at(TokenKind::LeftParen)) ++parens;
            if (at(TokenKind::RightParen)) { if (--parens < 0) { report("P0006","unmatched ')'"); return; } }
            if (at(TokenKind::LeftBracket)) ++brackets;
            if (at(TokenKind::RightBracket)) { if (--brackets < 0) { report("P0007","unmatched ']'"); return; } }
            if (at(TokenKind::Colon) && parens==0 && brackets==0) has_colon=true;
            if (at(TokenKind::ShiftLeft)) has_shift=true;
            if (at(TokenKind::Invalid)) { report("P0008","invalid token in statement"); return; }
            has_content=true;
            const auto consumed = advance();
            // The documented console form show($name) also permits an omitted semicolon.
            if (start < tokens_.size() && tokens_[start].kind == TokenKind::Identifier &&
                tokens_[start].lexeme == "show" && consumed.kind == TokenKind::RightParen &&
                parens == 0 && brackets == 0 &&
                (at(TokenKind::EndOfFile) || current().location.line > consumed.location.line)) {
                ++result_.statement_count;
                return;
            }
        }
        if (parens!=0 || brackets!=0) { report("P0009","unclosed parenthesis or list bracket"); return; }
        if (at(TokenKind::RightBrace)) {
            if (has_content) report("P0010","missing ';' before closing block");
            return;
        }
        if (at(TokenKind::EndOfFile) && has_content)
            report("P0011","statement must end with ';' or a block");
        (void)has_shift;
        (void)function_definition;
    }
    void parse_block() {
        ++result_.block_count;
        while (!at(TokenKind::EndOfFile) && !failed_ && !at(TokenKind::RightBrace))
            parse_statement();
        if (!failed_ && !accept(TokenKind::RightBrace))
            report("P0012","unclosed block; expected '}'");
    }

    const std::vector<Token>& tokens_;
    std::vector<Diagnostic>& diagnostics_;
    std::size_t index_{0};
    bool failed_{false};
    ParseResult result_{};
};
} // namespace

ParseResult Parser::parse(const CompilerContext& context, SourceFileId source_id,
                          std::vector<Diagnostic>& diagnostics) const {
    const auto* source=context.find_source(source_id);
    if (!source) {
        diagnostics.push_back(Diagnostic{DiagnosticSeverity::Error,"P0000",
            "unknown source file identifier",SourceLocation{source_id,0,0,1,1}});
        return {};
    }
    std::vector<Diagnostic> lexical;
    const auto tokens=Lexer{}.tokenize(context,source_id,lexical);
    diagnostics.insert(diagnostics.end(),lexical.begin(),lexical.end());
    if (!lexical.empty()) return {};
    return SyntaxParser(tokens,diagnostics).run();
}
} // namespace mo2::compiler
