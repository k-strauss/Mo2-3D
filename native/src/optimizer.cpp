#include "mo2/compiler/optimizer.hpp"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

namespace mo2::compiler {
namespace {
struct StackValue { bool known{false}; long double value{0}; std::size_t instruction{0}; };

bool parse_number(const std::string& text,long double& value) {
    if(text.empty()) return false;
    char* end=nullptr; errno=0;
    value=std::strtold(text.c_str(),&end);
    return errno!=ERANGE && end==text.c_str()+text.size() && std::isfinite(value);
}
std::string format_number(long double value) {
    std::ostringstream out;
    out<<std::setprecision( std::numeric_limits<long double>::max_digits10 )<<value;
    return out.str();
}
bool calculate(const std::string& op,long double a,long double b,long double& out) {
    if(op=="+") out=a+b;
    else if(op=="-") out=a-b;
    else if(op=="*") out=a*b;
    else if(op=="/") { if(b==0) return false; out=a/b; }
    else if(op=="%") { if(b==0) return false; out=std::fmod(a,b); }
    else if(op=="==") out=a==b?1:0;
    else if(op=="!=") out=a!=b?1:0;
    else if(op=="<") out=a<b?1:0;
    else if(op=="<=") out=a<=b?1:0;
    else if(op==">") out=a>b?1:0;
    else if(op==">=") out=a>=b?1:0;
    else if(op=="&&") out=(a!=0&&b!=0)?1:0;
    else if(op=="||") out=(a!=0||b!=0)?1:0;
    else return false;
    return std::isfinite(out);
}
} // namespace

OptimizationResult IrOptimizer::optimize(const IrModule& input,const OptimizationOptions& options) const {
    OptimizationResult result;
    result.module=input;
    result.report.instructions_before=input.instructions.size();
    if(!input.valid) return result;
    if(options.level==OptimizationLevel::None || !options.fold_constants) {
        result.report.instructions_after=input.instructions.size();
        result.report.success=true;
        return result;
    }

    std::vector<IrInstruction> work=input.instructions;
    std::vector<bool> removed(work.size(),false);
    std::vector<StackValue> stack;
    for(std::size_t i=0;i<work.size();++i) {
        auto& ins=work[i];
        switch(ins.opcode) {
        case IrOpcode::LoadConstant: {
            long double value=0;
            const bool known=!ins.operands.empty() && parse_number(ins.operands.front(),value);
            stack.push_back({known,value,i});
            break;
        }
        case IrOpcode::LoadVariable:
            stack.push_back({false,0,i});
            break;
        case IrOpcode::BinaryOperator: {
            if(stack.size()<2 || ins.operands.empty()) { stack.clear(); break; }
            const auto rhs=stack.back();stack.pop_back();
            const auto lhs=stack.back();stack.pop_back();
            long double folded=0;
            if(lhs.known&&rhs.known&&calculate(ins.operands.front(),lhs.value,rhs.value,folded)) {
                removed[lhs.instruction]=true;
                removed[rhs.instruction]=true;
                ins.opcode=IrOpcode::LoadConstant;
                ins.operands={format_number(folded)};
                ++result.report.constants_folded;
                stack.push_back({true,folded,i});
            } else stack.push_back({false,0,i});
            break;
        }
        case IrOpcode::UnaryOperator: {
            if(stack.empty()||ins.operands.empty()) { stack.clear(); break; }
            auto value=stack.back();stack.pop_back();
            long double folded=0;
            const auto& op=ins.operands.front();
            bool can_fold=value.known;
            if(op=="-") folded=-value.value;
            else if(op=="!") folded=value.value==0?1:0;
            else can_fold=false;
            if(can_fold&&std::isfinite(folded)) {
                removed[value.instruction]=true;
                ins.opcode=IrOpcode::LoadConstant;
                ins.operands={format_number(folded)};
                ++result.report.constants_folded;
                stack.push_back({true,folded,i});
            } else stack.push_back({false,0,i});
            break;
        }
        case IrOpcode::StoreVariable:
        case IrOpcode::EvaluateExpression:
            if(!stack.empty()) stack.pop_back();
            break;
        case IrOpcode::CallFunction:
            stack.push_back({false,0,i});
            break;
        case IrOpcode::BeginFunction:
        case IrOpcode::EndFunction:
        case IrOpcode::BeginControl:
        case IrOpcode::EndControl:
        case IrOpcode::CallProcedure:
            stack.clear();
            break;
        }
    }

    result.module.instructions.clear();
    result.module.instructions.reserve(work.size());
    for(std::size_t i=0;i<work.size();++i)
        if(!removed[i]) result.module.instructions.push_back(std::move(work[i]));
    result.report.instructions_after=result.module.instructions.size();
    result.report.instructions_removed=result.report.instructions_before-result.report.instructions_after;
    result.report.success=true;
    return result;
}

std::string to_string(OptimizationLevel level) {
    switch(level) {
        case OptimizationLevel::None:return "none";
        case OptimizationLevel::Basic:return "basic";
    }
    return "unknown";
}
} // namespace mo2::compiler
