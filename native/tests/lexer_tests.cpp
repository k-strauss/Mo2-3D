#include "mo2/compiler/lexer.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
    using namespace mo2::compiler;
    CompilerContext context;
    const auto source = context.add_source("lexer.mo2",
        "score << 12.5;\n"
        "if : $score>=10 && true { show(\"ok\\n!\"); }\n"
        "// line comment\n"
        "/// block\ncomment ///\n"
        "# legacy comment\n"
        "value << [1, 2, 3];");
    std::vector<Diagnostic> diagnostics;
    const auto tokens = Lexer{}.tokenize(context, source, diagnostics);
    assert(diagnostics.empty());
    assert(!tokens.empty() && tokens.back().kind == TokenKind::EndOfFile);

    bool saw_shift = false, saw_number = false, saw_greater_equal = false;
    bool saw_and = false, saw_string = false, saw_array = false;
    for (const auto& token : tokens) {
        saw_shift |= token.kind == TokenKind::ShiftLeft;
        saw_number |= token.kind == TokenKind::Number && token.lexeme == "12.5";
        saw_greater_equal |= token.kind == TokenKind::GreaterEqual;
        saw_and |= token.kind == TokenKind::LogicalAnd;
        saw_string |= token.kind == TokenKind::String;
        saw_array |= token.kind == TokenKind::LeftBracket;
        if (token.kind != TokenKind::EndOfFile) {
            assert(token.location.file_id == source);
            assert(token.location.line >= 1 && token.location.column >= 1);
        }
    }
    assert(saw_shift && saw_number && saw_greater_equal && saw_and && saw_string && saw_array);

    const auto bad_source = context.add_source("bad.mo2", "score & 2;\nname << \"broken;");
    diagnostics.clear();
    const auto bad_tokens = Lexer{}.tokenize(context, bad_source, diagnostics);
    assert(!bad_tokens.empty());
    assert(diagnostics.size() >= 2);

    diagnostics.clear();
    assert(Lexer{}.tokenize(context, 99999, diagnostics).empty());
    assert(diagnostics.size() == 1 && diagnostics.front().code == "L0000");
    assert(to_string(TokenKind::ShiftLeft) == "<<");
    return 0;
}
