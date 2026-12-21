#include "mo2/compiler/parser.hpp"

#include <cassert>
#include <iostream>

using namespace mo2::compiler;

int main() {
    CompilerContext context;
    const auto good=context.add_source("valid.mo2", R"(
score << 0;
window : x=800, y=600, title="Demo";
!soigner : {
    life << $life + 10;
}
if : $score>=10 {
    show($score);
} else {
    score << 1;
}
soigner;
)");
    std::vector<Diagnostic> diagnostics;
    const auto parsed=Parser{}.parse(context,good,diagnostics);
    assert(parsed.success);
    assert(parsed.statement_count >= 6);
    assert(parsed.block_count == 3);
    assert(diagnostics.empty());

    const auto bad=context.add_source("invalid.mo2", "score << 10");
    diagnostics.clear();
    const auto rejected=Parser{}.parse(context,bad,diagnostics);
    assert(!rejected.success);
    assert(!diagnostics.empty());

    const auto missing=context.add_source("missing.mo2", "!action : { score << 1;");
    diagnostics.clear();
    const auto broken=Parser{}.parse(context,missing,diagnostics);
    assert(!broken.success);
    assert(!diagnostics.empty());

    std::cout << "Mo2-3D parser structural tests passed\n";
}
