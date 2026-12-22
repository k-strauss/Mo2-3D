#include "mo2/compiler/ir.hpp"
#include <cassert>
#include <iostream>
using namespace mo2::compiler;
int main() {
 CompilerContext context;
 const auto id=context.add_source("ir.mo2",R"(
score << 10;
next << $score + 2 * 3;
show : $next;
!heal : {
 life << $next + 1;
}
if : $next >= 10 {
 result << true;
}
)");
 std::vector<Diagnostic> diagnostics;
 const auto ast=AstBuilder{}.build(context,id,diagnostics);
 assert(ast.valid&&diagnostics.empty());
 const auto ir=IrBuilder{}.lower(ast,diagnostics);
 assert(ir.valid&&!ir.instructions.empty());
 bool load=false,store=false,binary=false,proc=false,begin_fn=false,end_fn=false,control=false;
 for(const auto& ins:ir.instructions) {
  load|=ins.opcode==IrOpcode::LoadConstant||ins.opcode==IrOpcode::LoadVariable;
  store|=ins.opcode==IrOpcode::StoreVariable;
  binary|=ins.opcode==IrOpcode::BinaryOperator;
  proc|=ins.opcode==IrOpcode::CallProcedure;
  begin_fn|=ins.opcode==IrOpcode::BeginFunction;
  end_fn|=ins.opcode==IrOpcode::EndFunction;
  control|=ins.opcode==IrOpcode::BeginControl;
 }
 assert(load&&store&&binary&&proc&&begin_fn&&end_fn&&control);
 assert(diagnostics.empty());
 std::cout<<"Mo2-3D IR tests passed\n";
}
