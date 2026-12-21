#include "mo2/compiler/ast.hpp"

#include <cassert>
#include <iostream>

using namespace mo2::compiler;

int main() {
    CompilerContext context;
    const auto id=context.add_source("ast.mo2", R"(
score << 10;
window : x=800, y=600;
!heal : {
    life << $life + 10;
}
if : $score>=10 {
    show($score);
}
)");
    std::vector<Diagnostic> diagnostics;
    const auto ast=AstBuilder{}.build(context,id,diagnostics);
    assert(ast.valid);
    assert(ast.root);
    assert(ast.root->kind==AstNodeKind::Program);
    assert(ast.root->children.size()==4);
    assert(ast.root->children[0]->kind==AstNodeKind::VariableAssignment);
    assert(ast.root->children[1]->kind==AstNodeKind::ProcedureCommand);
    assert(ast.root->children[2]->kind==AstNodeKind::FunctionDefinition);
    assert(ast.root->children[3]->kind==AstNodeKind::ControlStatement);
    assert(ast.node_count>ast.root->children.size());
    assert(diagnostics.empty());

    const auto broken=context.add_source("broken.mo2","!heal : { life << 1;");
    diagnostics.clear();
    const auto invalid=AstBuilder{}.build(context,broken,diagnostics);
    assert(!invalid.valid);
    assert(!diagnostics.empty());
    std::cout << "Mo2-3D AST tests passed\n";
}
