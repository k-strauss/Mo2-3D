#include "mo2/compiler/type_checker.hpp"

#include <cassert>
#include <iostream>

using namespace mo2::compiler;

int main() {
    CompilerContext context;
    const auto id=context.add_source("types.mo2",
        "score << 10;\nratio << 2.5;\nlabel << \"hero\";\n"
        "next << $score + 5;\nready << true;\n");
    std::vector<Diagnostic> diagnostics;
    const auto ast=AstBuilder{}.build(context,id,diagnostics);
    assert(ast.valid && diagnostics.empty());
    const auto checked=TypeChecker{}.check(ast,diagnostics);
    assert(checked.success);
    assert(checked.checked_assignments==5);
    assert(checked.checked_references==1);
    assert(diagnostics.empty());

    const auto bad_id=context.add_source("bad_types.mo2",
        "score << 10;\ntext << \"hello\";\nresult << $score + $text;\n");
    diagnostics.clear();
    const auto bad_ast=AstBuilder{}.build(context,bad_id,diagnostics);
    assert(bad_ast.valid);
    const auto bad=TypeChecker{}.check(bad_ast,diagnostics);
    assert(!bad.success);
    assert(!diagnostics.empty());

    const auto unknown_id=context.add_source("unknown.mo2","result << $missing + 1;");
    diagnostics.clear();
    const auto unknown_ast=AstBuilder{}.build(context,unknown_id,diagnostics);
    assert(unknown_ast.valid);
    const auto unknown=TypeChecker{}.check(unknown_ast,diagnostics);
    assert(!unknown.success);
    std::cout << "Mo2-3D type checker tests passed\n";
}
