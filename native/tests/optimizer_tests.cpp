#include "mo2/compiler/optimizer.hpp"

#include <cassert>
#include <iostream>

using namespace mo2::compiler;

int main() {
    IrModule input;
    input.valid=true;
    input.instructions={
        {IrOpcode::LoadConstant,"%t0",{"2"},{}},
        {IrOpcode::LoadConstant,"%t1",{"3"},{}},
        {IrOpcode::BinaryOperator,"%t2",{"+"},{}},
        {IrOpcode::StoreVariable,{},{"score"},{}},
        {IrOpcode::LoadConstant,"%t3",{"8"},{}},
        {IrOpcode::LoadConstant,"%t4",{"2"},{}},
        {IrOpcode::BinaryOperator,"%t5",{"/"},{}},
        {IrOpcode::StoreVariable,{},{"half"},{}}
    };
    const auto optimized=IrOptimizer{}.optimize(input);
    assert(optimized.report.success);
    assert(optimized.report.constants_folded==2);
    assert(optimized.report.instructions_removed==4);
    assert(optimized.module.instructions.size()==4);
    assert(optimized.module.instructions[0].opcode==IrOpcode::LoadConstant);
    assert(optimized.module.instructions[0].operands[0]=="5");
    assert(optimized.module.instructions[2].opcode==IrOpcode::LoadConstant);
    assert(optimized.module.instructions[2].operands[0]=="4");

    OptimizationOptions disabled;
    disabled.level=OptimizationLevel::None;
    const auto unchanged=IrOptimizer{}.optimize(input,disabled);
    assert(unchanged.module.instructions.size()==input.instructions.size());
    assert(unchanged.report.constants_folded==0);

    IrModule invalid;
    const auto rejected=IrOptimizer{}.optimize(invalid);
    assert(!rejected.report.success);
    std::cout<<"Mo2-3D optimizer tests passed\n";
}
