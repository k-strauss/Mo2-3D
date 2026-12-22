#include "mo2/compiler/llvm_codegen.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace mo2::compiler {
namespace {
bool parse_number(const std::string& text,double& value) {
    if(text.empty()||text=="true"||text=="false") return false;
    char* end=nullptr;
    value=std::strtod(text.c_str(),&end);
    return end==text.c_str()+text.size() && end!=text.c_str() && std::isfinite(value);
}
std::string llvm_name(std::string_view name) {
    std::string out;
    for(unsigned char c:name) out.push_back(std::isalnum(c)||c=='_'||c=='.'?static_cast<char>(c):'_');
    if(out.empty()||std::isdigit(static_cast<unsigned char>(out.front()))) out="_"+out;
    return out;
}
std::string llvm_double(double value) {
    std::ostringstream out;
    out<<std::scientific<<std::setprecision(std::numeric_limits<double>::max_digits10-1)<<value;
    return out.str();
}
void diagnostic(std::vector<Diagnostic>& out,const char* code,const char* message,SourceLocation loc) {
    out.push_back({DiagnosticSeverity::Error,code,message,loc});
}
} // namespace

LlvmCodegenResult LlvmCodeGenerator::generate(const IrModule& module,const LlvmCodegenOptions& options) const {
    LlvmCodegenResult result;
    if(!module.valid) {
        diagnostic(result.diagnostics,"L0000","LLVM generation requires a valid IR module",{});
        return result;
    }

    std::unordered_set<std::string> variables;
    for(const auto& ins:module.instructions) {
        if(ins.opcode==IrOpcode::StoreVariable||ins.opcode==IrOpcode::LoadVariable) {
            if(ins.operands.empty()) {
                diagnostic(result.diagnostics,"L0001","variable instruction has no variable name",ins.location);
                continue;
            }
            variables.insert(llvm_name(ins.operands.front()));
        } else if(ins.opcode==IrOpcode::BeginFunction||ins.opcode==IrOpcode::EndFunction||
                  ins.opcode==IrOpcode::BeginControl||ins.opcode==IrOpcode::EndControl||
                  ins.opcode==IrOpcode::CallFunction||ins.opcode==IrOpcode::CallProcedure) {
            diagnostic(result.diagnostics,"L0002","function calls and control-flow constructs are not supported by this LLVM IR subset",ins.location);
        } else if(ins.opcode==IrOpcode::LoadConstant) {
            double value=0;
            if(ins.operands.empty()||!parse_number(ins.operands.front(),value))
                diagnostic(result.diagnostics,"L0003","only finite numeric constants are supported by this LLVM IR subset",ins.location);
        }
    }
    if(!result.diagnostics.empty()) return result;

    std::ostringstream out;
    out<<"; Mo2-3D generated LLVM IR\n";
    out<<"; Module: "<<llvm_name(options.module_name)<<"\n";
    if(!options.target_triple.empty()) out<<"target triple = \""<<options.target_triple<<"\"\n";
    out<<"\n";
    for(const auto& name:variables) out<<"@"<<name<<" = internal global double 0.0\n";
    if(!variables.empty()) out<<"\n";
    out<<"define i32 @main() {\nentry:\n";
    std::vector<std::string> stack;
    std::size_t temp=0;
    auto next=[&](){return "%v"+std::to_string(temp++);};
    auto pop=[&](const IrInstruction& ins)->std::string {
        if(stack.empty()) {
            diagnostic(result.diagnostics,"L0004","IR stack underflow during LLVM generation",ins.location);
            return "0.0";
        }
        auto value=stack.back();stack.pop_back();return value;
    };
    for(const auto& ins:module.instructions) {
        switch(ins.opcode) {
        case IrOpcode::LoadConstant: {
            double value=0;
            if(ins.operands.empty()||!parse_number(ins.operands.front(),value)) break;
            const auto name=next();
            out<<"  "<<name<<" = fadd double 0.0, "<<llvm_double(value)<<"\n";
            stack.push_back(name);
            break;
        }
        case IrOpcode::LoadVariable: {
            if(ins.operands.empty()) break;
            const auto name=next();
            out<<"  "<<name<<" = load double, ptr @"<<llvm_name(ins.operands.front())<<"\n";
            stack.push_back(name);
            break;
        }
        case IrOpcode::StoreVariable: {
            if(ins.operands.empty()) break;
            const auto value=pop(ins);
            out<<"  store double "<<value<<", ptr @"<<llvm_name(ins.operands.front())<<"\n";
            break;
        }
        case IrOpcode::BinaryOperator: {
            if(ins.operands.empty()) { diagnostic(result.diagnostics,"L0005","binary operation has no operator",ins.location);break; }
            const auto rhs=pop(ins),lhs=pop(ins);
            const auto name=next();
            const auto& op=ins.operands.front();
            if(op=="+"||op=="-"||op=="*"||op=="/"||op=="%") {
                const char* opcode=op=="+"?"fadd":op=="-"?"fsub":op=="*"?"fmul":op=="/"?"fdiv":" frem";
                out<<"  "<<name<<" = "<<opcode<<" double "<<lhs<<", "<<rhs<<"\n";
                stack.push_back(name);
            } else {
                std::string predicate;
                if(op=="==") predicate="oeq"; else if(op=="!=") predicate="one";
                else if(op=="<") predicate="olt"; else if(op=="<=") predicate="ole";
                else if(op==">") predicate="ogt"; else if(op==">=") predicate="oge";
                else if(op=="&&"||op=="||") {
                    const auto a=next(),b=next();
                    out<<"  "<<a<<" = fcmp one double "<<lhs<<", 0.0\n";
                    out<<"  "<<b<<" = fcmp one double "<<rhs<<", 0.0\n";
                    out<<"  "<<name<<" = "<<(op=="&&"?"and":"or")<<" i1 "<<a<<", "<<b<<"\n";
                    const auto extended=next();
                    out<<"  "<<extended<<" = uitofp i1 "<<name<<" to double\n";
                    stack.push_back(extended);
                    break;
                } else { diagnostic(result.diagnostics,"L0006","unsupported binary operator in LLVM generation",ins.location);break; }
                out<<"  "<<name<<" = fcmp "<<predicate<<" double "<<lhs<<", "<<rhs<<"\n";
                const auto extended=next();
                out<<"  "<<extended<<" = uitofp i1 "<<name<<" to double\n";
                stack.push_back(extended);
            }
            break;
        }
        case IrOpcode::UnaryOperator: {
            if(ins.operands.empty()) { diagnostic(result.diagnostics,"L0007","unary operation has no operator",ins.location);break; }
            const auto value=pop(ins),name=next();
            if(ins.operands.front()=="-") out<<"  "<<name<<" = fneg double "<<value<<"\n";
            else if(ins.operands.front()=="!") {
                const auto bit=next();
                out<<"  "<<bit<<" = fcmp oeq double "<<value<<", 0.0\n";
                out<<"  "<<name<<" = uitofp i1 "<<bit<<" to double\n";
            } else { diagnostic(result.diagnostics,"L0008","unsupported unary operator in LLVM generation",ins.location);break; }
            stack.push_back(name);
            break;
        }
        case IrOpcode::EvaluateExpression:
            if(!stack.empty()) stack.pop_back();
            break;
        default: break;
        }
    }
    if(!stack.empty()) diagnostic(result.diagnostics,"L0009","LLVM generation ended with unconsumed expression values",module.instructions.empty()?SourceLocation{}:module.instructions.back().location);
    if(!result.diagnostics.empty()) return result;
    out<<"  ret i32 0\n}\n";
    result.ir_text=out.str();
    result.success=true;
    return result;
}
} // namespace mo2::compiler
