#pragma once

#include "mo2/compiler/compiler_context.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace mo2::compiler {

enum class TokenKind {
    EndOfFile,
    Identifier,
    Number,
    String,
    LeftParen, RightParen,
    LeftBrace, RightBrace,
    LeftBracket, RightBracket,
    Colon, Semicolon, Comma, Dot,
    Plus, Minus, Star, Slash, Percent,
    Assign, Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    ShiftLeft, LogicalAnd, LogicalOr, Bang, Dollar,
    Invalid
};

struct Token {
    TokenKind kind{TokenKind::Invalid};
    std::string lexeme;
    SourceLocation location{};
};

class Lexer {
public:
    // Returns tokens ending with EndOfFile. Lexical errors are added to context.
    std::vector<Token> tokenize(const CompilerContext& context, SourceFileId source_id,
                                std::vector<Diagnostic>& diagnostics) const;
};

std::string_view to_string(TokenKind kind) noexcept;

} // namespace mo2::compiler
