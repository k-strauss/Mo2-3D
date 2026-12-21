#include "mo2/compiler/lexer.hpp"

#include <cctype>
#include <string>
#include <utility>

namespace mo2::compiler {
namespace {

class Scanner {
public:
    Scanner(const SourceFile& source, std::vector<Diagnostic>& diagnostics)
        : source_(source), diagnostics_(diagnostics), text_(source.contents) {}

    std::vector<Token> run() {
        while (!at_end()) scan_one();
        tokens_.push_back(make(TokenKind::EndOfFile, "", start_, line_, column_));
        return std::move(tokens_);
    }

private:
    bool at_end() const { return current_ >= text_.size(); }
    char peek(std::size_t lookahead = 0) const {
        const auto index = current_ + lookahead;
        return index < text_.size() ? text_[index] : '\0';
    }
    char advance() {
        const char value = text_[current_++];
        if (value == '\n') { ++line_; column_ = 1; }
        else { ++column_; }
        return value;
    }
    bool match(char expected) {
        if (at_end() || peek() != expected) return false;
        advance();
        return true;
    }
    static bool alpha(char c) {
        const auto u = static_cast<unsigned char>(c);
        return std::isalpha(u) != 0 || c == '_';
    }
    static bool digit(char c) {
        return std::isdigit(static_cast<unsigned char>(c)) != 0;
    }
    static bool alnum(char c) { return alpha(c) || digit(c); }

    Token make(TokenKind kind, std::string lexeme, std::size_t offset,
               std::uint32_t line, std::uint32_t column) const {
        return Token{kind, std::move(lexeme),
            SourceLocation{source_.id, offset, current_ - offset, line, column}};
    }
    void error(std::string code, std::string message, std::size_t offset,
               std::uint32_t line, std::uint32_t column) {
        diagnostics_.push_back(Diagnostic{DiagnosticSeverity::Error, std::move(code),
            std::move(message), SourceLocation{source_.id, offset,
            current_ - offset, line, column}});
    }
    void emit(TokenKind kind) {
        tokens_.push_back(make(kind, text_.substr(start_, current_ - start_), start_,
                               start_line_, start_column_));
    }
    void skip_line_comment() {
        while (!at_end() && peek() != '\n') advance();
    }
    void skip_block_comment() {
        advance(); advance(); advance(); // opening ///
        while (!at_end()) {
            if (peek() == '/' && peek(1) == '/' && peek(2) == '/') {
                advance(); advance(); advance();
                return;
            }
            advance();
        }
        error("L0002", "comment block is not closed", start_, start_line_, start_column_);
    }
    void scan_number() {
        while (digit(peek())) advance();
        if (peek() == '.' && digit(peek(1))) {
            advance();
            while (digit(peek())) advance();
        }
        if (peek() == 'e' || peek() == 'E') {
            const auto exponent_offset = current_;
            const auto exponent_line = line_;
            const auto exponent_column = column_;
            advance();
            if (peek() == '+' || peek() == '-') advance();
            if (!digit(peek())) {
                error("L0003", "invalid numeric exponent", exponent_offset,
                      exponent_line, exponent_column);
            } else {
                while (digit(peek())) advance();
            }
        }
        emit(TokenKind::Number);
    }
    void scan_string() {
        bool terminated = false;
        while (!at_end()) {
            if (peek() == '"') { advance(); terminated = true; break; }
            if (peek() == '\n' || peek() == '\r') break;
            if (peek() == '\\') {
                advance();
                if (at_end()) break;
                const char escaped = advance();
                if (escaped != '"' && escaped != '\\' && escaped != 'n' &&
                    escaped != 'r' && escaped != 't') {
                    error("L0004", "unsupported escape sequence", current_ - 2,
                          line_, column_ > 2 ? column_ - 2 : 1);
                }
            } else {
                advance();
            }
        }
        if (!terminated) {
            error("L0005", "string literal is not closed", start_, start_line_, start_column_);
            emit(TokenKind::Invalid);
        } else {
            emit(TokenKind::String);
        }
    }
    void scan_one() {
        while (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n') advance();
        if (at_end()) return;
        start_ = current_; start_line_ = line_; start_column_ = column_;
        const char c = advance();

        if (c == '#') { skip_line_comment(); return; }
        if (c == '/' && peek() == '/' && peek(1) == '/') {
            skip_block_comment(); return;
        }
        if (c == '/' && peek() == '/') { skip_line_comment(); return; }
        if (alpha(c)) {
            while (alnum(peek())) advance();
            emit(TokenKind::Identifier); return;
        }
        if (digit(c)) { scan_number(); return; }
        if (c == '"') { scan_string(); return; }

        switch (c) {
        case '(': emit(TokenKind::LeftParen); return;
        case ')': emit(TokenKind::RightParen); return;
        case '{': emit(TokenKind::LeftBrace); return;
        case '}': emit(TokenKind::RightBrace); return;
        case '[': emit(TokenKind::LeftBracket); return;
        case ']': emit(TokenKind::RightBracket); return;
        case ':': emit(TokenKind::Colon); return;
        case ';': emit(TokenKind::Semicolon); return;
        case ',': emit(TokenKind::Comma); return;
        case '.': emit(TokenKind::Dot); return;
        case '+': emit(TokenKind::Plus); return;
        case '-': emit(TokenKind::Minus); return;
        case '*': emit(TokenKind::Star); return;
        case '/': emit(TokenKind::Slash); return;
        case '%': emit(TokenKind::Percent); return;
        case '!': emit(match('=') ? TokenKind::NotEqual : TokenKind::Bang); return;
        case '
        case '=': emit(match('=') ? TokenKind::Equal : TokenKind::Assign); return;
        case '<':
            if (match('<')) emit(TokenKind::ShiftLeft);
            else emit(match('=') ? TokenKind::LessEqual : TokenKind::Less);
            return;
        case '>': emit(match('=') ? TokenKind::GreaterEqual : TokenKind::Greater); return;
        case '&':
            if (match('&')) emit(TokenKind::LogicalAnd);
            else { error("L0001", "unexpected '&'; use '&&'", start_, start_line_, start_column_); emit(TokenKind::Invalid); }
            return;
        case '|':
            if (match('|')) emit(TokenKind::LogicalOr);
            else { error("L0001", "unexpected '|'; use '||'", start_, start_line_, start_column_); emit(TokenKind::Invalid); }
            return;
        default:
            error("L0001", "unexpected character", start_, start_line_, start_column_);
            emit(TokenKind::Invalid);
            return;
        }
    }

    const SourceFile& source_;
    std::vector<Diagnostic>& diagnostics_;
    const std::string& text_;
    std::vector<Token> tokens_;
    std::size_t current_{0}, start_{0};
    std::uint32_t line_{1}, column_{1}, start_line_{1}, start_column_{1};
};

} // namespace

std::vector<Token> Lexer::tokenize(const CompilerContext& context, SourceFileId source_id,
                                  std::vector<Diagnostic>& diagnostics) const {
    const auto* source = context.find_source(source_id);
    if (!source) {
        diagnostics.push_back(Diagnostic{DiagnosticSeverity::Error, "L0000",
            "unknown source file identifier", SourceLocation{source_id, 0, 0, 1, 1}});
        return {};
    }
    return Scanner(*source, diagnostics).run();
}

std::string_view to_string(TokenKind kind) noexcept {
    switch (kind) {
    case TokenKind::EndOfFile: return "eof";
    case TokenKind::Identifier: return "identifier";
    case TokenKind::Number: return "number";
    case TokenKind::String: return "string";
    case TokenKind::LeftParen: return "(";
    case TokenKind::RightParen: return ")";
    case TokenKind::LeftBrace: return "{";
    case TokenKind::RightBrace: return "}";
    case TokenKind::LeftBracket: return "[";
    case TokenKind::RightBracket: return "]";
    case TokenKind::Colon: return ":";
    case TokenKind::Semicolon: return ";";
    case TokenKind::Comma: return ",";
    case TokenKind::Dot: return ".";
    case TokenKind::Plus: return "+";
    case TokenKind::Minus: return "-";
    case TokenKind::Star: return "*";
    case TokenKind::Slash: return "/";
    case TokenKind::Percent: return "%";
    case TokenKind::Assign: return "=";
    case TokenKind::Equal: return "==";
    case TokenKind::NotEqual: return "!=";
    case TokenKind::Less: return "<";
    case TokenKind::LessEqual: return "<=";
    case TokenKind::Greater: return ">";
    case TokenKind::GreaterEqual: return ">=";
    case TokenKind::ShiftLeft: return "<<";
    case TokenKind::LogicalAnd: return "&&";
    case TokenKind::LogicalOr: return "||";
    case TokenKind::Bang: return "!";
    case TokenKind::Dollar: return "$";
    case TokenKind::Invalid: return "invalid";
    }
    return "unknown";
}

} // namespace mo2::compiler
: emit(TokenKind::Dollar); return;
        case '=': emit(match('=') ? TokenKind::Equal : TokenKind::Assign); return;
        case '<':
            if (match('<')) emit(TokenKind::ShiftLeft);
            else emit(match('=') ? TokenKind::LessEqual : TokenKind::Less);
            return;
        case '>': emit(match('=') ? TokenKind::GreaterEqual : TokenKind::Greater); return;
        case '&':
            if (match('&')) emit(TokenKind::LogicalAnd);
            else { error("L0001", "unexpected '&'; use '&&'", start_, start_line_, start_column_); emit(TokenKind::Invalid); }
            return;
        case '|':
            if (match('|')) emit(TokenKind::LogicalOr);
            else { error("L0001", "unexpected '|'; use '||'", start_, start_line_, start_column_); emit(TokenKind::Invalid); }
            return;
        default:
            error("L0001", "unexpected character", start_, start_line_, start_column_);
            emit(TokenKind::Invalid);
            return;
        }
    }

    const SourceFile& source_;
    std::vector<Diagnostic>& diagnostics_;
    const std::string& text_;
    std::vector<Token> tokens_;
    std::size_t current_{0}, start_{0};
    std::uint32_t line_{1}, column_{1}, start_line_{1}, start_column_{1};
};

} // namespace

std::vector<Token> Lexer::tokenize(const CompilerContext& context, SourceFileId source_id,
                                  std::vector<Diagnostic>& diagnostics) const {
    const auto* source = context.find_source(source_id);
    if (!source) {
        diagnostics.push_back(Diagnostic{DiagnosticSeverity::Error, "L0000",
            "unknown source file identifier", SourceLocation{source_id, 0, 0, 1, 1}});
        return {};
    }
    return Scanner(*source, diagnostics).run();
}

std::string_view to_string(TokenKind kind) noexcept {
    switch (kind) {
    case TokenKind::EndOfFile: return "eof";
    case TokenKind::Identifier: return "identifier";
    case TokenKind::Number: return "number";
    case TokenKind::String: return "string";
    case TokenKind::LeftParen: return "(";
    case TokenKind::RightParen: return ")";
    case TokenKind::LeftBrace: return "{";
    case TokenKind::RightBrace: return "}";
    case TokenKind::LeftBracket: return "[";
    case TokenKind::RightBracket: return "]";
    case TokenKind::Colon: return ":";
    case TokenKind::Semicolon: return ";";
    case TokenKind::Comma: return ",";
    case TokenKind::Dot: return ".";
    case TokenKind::Plus: return "+";
    case TokenKind::Minus: return "-";
    case TokenKind::Star: return "*";
    case TokenKind::Slash: return "/";
    case TokenKind::Percent: return "%";
    case TokenKind::Assign: return "=";
    case TokenKind::Equal: return "==";
    case TokenKind::NotEqual: return "!=";
    case TokenKind::Less: return "<";
    case TokenKind::LessEqual: return "<=";
    case TokenKind::Greater: return ">";
    case TokenKind::GreaterEqual: return ">=";
    case TokenKind::ShiftLeft: return "<<";
    case TokenKind::LogicalAnd: return "&&";
    case TokenKind::LogicalOr: return "||";
    case TokenKind::Bang: return "!";
    case TokenKind::Invalid: return "invalid";
    }
    return "unknown";
}

} // namespace mo2::compiler
