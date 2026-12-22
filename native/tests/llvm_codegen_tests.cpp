#include "mo2/compiler/llvm_codegen.hpp"

#include <cassert>
#include <iostream>

using namespace mo2::compiler;

int main() {
    IrModule module;
    module.valid=true;
    module.instructions={
        {IrOpcode::LoadConstant,"%t0",{"2"},{}},
        {IrOpcode::LoadConstant,"%t1",{"3"},{}},
        {IrOpcode::BinaryOperator,"%t2",{"+"},{}},
        {IrOpcode::StoreVariable,{},{"score"},{}},
        {IrOpcode::LoadVariable,"%t3",{"score"},{}},
        {IrOpcode::LoadConstant,"%t4",{"10"},{}},
        {IrOpcode::BinaryOperator,"%t5",{"<"},{}},
        {IrOpcode::EvaluateExpression,{}, {},{}}
    };
    LlvmCodegenOptions options;
    options.module_name="sample-game";
    options.target_triple="x86_64-unknown-linux-gnu";
    const auto generated=LlvmCodeGenerator{}.generate(module,options);
    assert(generated.success);
    assert(generated.ir_text.find("@score = internal global double")!=std::string::npos);
    assert(generated.ir_text.find("fadd double")!=std::string::npos);
    assert(generated.ir_text.find("fcmp olt double")!=std::string::npos);
    assert(generated.ir_text.find("target triple = \"x86_64-unknown-linux-gnu\"")!=std::string::npos);

    IrModule unsupported;
    unsupported.valid=true;
    unsupported.instructions={{IrOpcode::BeginControl,"if",{},{} }};
    const auto rejected=LlvmCodeGenerator{}.generate(unsupported);
    assert(!rejected.success&&!rejected.diagnostics.empty());

    const auto invalid=LlvmCodeGenerator{}.generate(IrModule{});
    assert(!invalid.success);
    std::cout<<"Mo2-3D LLVM code generation tests passed\n";
}
