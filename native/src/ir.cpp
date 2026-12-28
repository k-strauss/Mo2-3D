#include "mo2/compiler/ir.hpp"

#include <algorithm>
#include <unordered_map>
#include <utility>

namespace mo2::compiler {
namespace {
int precedence(const std::string& op) {
    if(op=="||") return 1;
    if(op=="&&") return 2;
    if(op=="=="||op=="!="||op=="<"||op=="<="||op==">"||op==">=") return 3;
    if(op=="+"||op=="-") return 4;
    if(op=="*"||op=="/"||op=="%") return 5;
    return -1;
}
bool is_operator(const AstNode& n) { return n.kind==AstNodeKind::Operator && precedence(n.value)>=0; }

struct Lowerer {
    std::vector<Diagnostic>& diagnostics;
    IrModule module;
    std::size_t temporary{0};

    void error(const char* code,const char* message,SourceLocation loc) {
        diagnostics.push_back({DiagnosticSeverity::Error,code,message,loc});
    }
    std::string temp() { return "%t"+std::to_string(temporary++); }
    void emit(IrOpcode op,std::string result,std::vector<std::string> operands,SourceLocation loc) {
        module.instructions.push_back({op,std::move(result),std::move(operands),loc});
    }
    void flatten(const AstNode& n,std::vector<const AstNode*>& out) const {
        if(n.kind==AstNodeKind::Group) {
            for(const auto& child:n.children) flatten(*child,out);
        } else out.push_back(&n);
    }
    std::string function_name(const AstNode& n) const {
        bool bang=false;
        for(const auto& child:n.children) {
            if(child->kind==AstNodeKind::Operator&&child->value=="!") { bang=true; continue; }
            if(bang&&child->kind==AstNodeKind::Identifier) return child->value;
        }
        return {};
    }
    void lower_expression(const std::vector<const AstNode*>& tokens) {
        std::vector<const AstNode*> operators;
        for(std::size_t i=0;i<tokens.size();++i) {
            const auto& n=*tokens[i];
            if(n.kind==AstNodeKind::NumberLiteral||n.kind==AstNodeKind::StringLiteral) {
                emit(IrOpcode::LoadConstant,temp(),{n.value},n.location);
            } else if(n.kind==AstNodeKind::VariableReference) {
                emit(IrOpcode::LoadVariable,temp(),{n.value.size()>1?n.value.substr(1):std::string{}},n.location);
            } else if(n.kind==AstNodeKind::Identifier&&(n.value=="true"||n.value=="false")) {
                emit(IrOpcode::LoadConstant,temp(),{n.value},n.location);
            } else if(n.kind==AstNodeKind::Identifier && i+1<tokens.size() &&
                      tokens[i+1]->kind==AstNodeKind::Group && tokens[i+1]->value=="(") {
                std::vector<std::string> args;
                std::vector<const AstNode*> arg_tokens;
                flatten(*tokens[i+1],arg_tokens);
                for(const auto* arg:arg_tokens) {
                    if(arg->kind==AstNodeKind::VariableReference) args.push_back(arg->value);
                    else if(arg->kind==AstNodeKind::NumberLiteral||arg->kind==AstNodeKind::StringLiteral||arg->kind==AstNodeKind::Identifier)
                        args.push_back(arg->value);
                }
                emit(IrOpcode::CallFunction,temp(),[&](){std::vector<std::string> v{n.value};v.insert(v.end(),args.begin(),args.end());return v;}(),n.location);
                ++i;
            } else if(n.kind==AstNodeKind::Operator && (n.value=="!" || n.value=="-") &&
                      (i==0 || is_operator(*tokens[i-1]))) {
                operators.push_back(&n);
            } else if(is_operator(n)) {
                while(!operators.empty() && precedence(operators.back()->value)>=precedence(n.value)) {
                    const auto* op=operators.back(); operators.pop_back();
                    emit(IrOpcode::BinaryOperator,temp(),{op->value},op->location);
                }
                operators.push_back(&n);
            }
        }
        while(!operators.empty()) {
            const auto* op=operators.back();operators.pop_back();
            emit(op->value=="!"||op->value=="-"?IrOpcode::UnaryOperator:IrOpcode::BinaryOperator,
                 temp(),{op->value},op->location);
        }
    }
    void visit(const AstNode& n) {
        if(n.kind==AstNodeKind::Block) {
            for(const auto& child:n.children) visit(*child);
            return;
        }
        if(n.kind==AstNodeKind::VariableAssignment) {
            std::vector<const AstNode*> tokens;for(const auto& child:n.children) flatten(*child,tokens);
            if(tokens.size()<3||tokens[0]->kind!=AstNodeKind::Identifier||tokens[1]->value!="<<") {
                error("I0001","malformed variable assignment cannot be lowered",n.location);return;
            }
            std::vector<const AstNode*> expression(tokens.begin()+2,tokens.end());
            lower_expression(expression);
            emit(IrOpcode::StoreVariable,{}, {tokens[0]->value},n.location);
            return;
        }
        if(n.kind==AstNodeKind::FunctionDefinition) {
            const auto name=function_name(n);
            if(name.empty()) {error("I0002","function definition has no name",n.location);return;}
            emit(IrOpcode::BeginFunction,name,{},n.location);
            for(const auto& child:n.children) if(child->kind==AstNodeKind::Block) visit(*child);
            emit(IrOpcode::EndFunction,name,{},n.location);
            return;
        }
        if(n.kind==AstNodeKind::ControlStatement) {
            std::vector<const AstNode*> tokens;for(const auto& child:n.children) flatten(*child,tokens);
            std::vector<std::string> condition;
            for(const auto* token:tokens)
                if(token->kind==AstNodeKind::VariableReference||token->kind==AstNodeKind::NumberLiteral||
                   token->kind==AstNodeKind::StringLiteral||token->kind==AstNodeKind::Operator||
                   token->kind==AstNodeKind::Identifier) condition.push_back(token->value);
            emit(IrOpcode::BeginControl,n.value,std::move(condition),n.location);
            for(const auto& child:n.children) if(child->kind==AstNodeKind::Block) visit(*child);
            emit(IrOpcode::EndControl,n.value,{},n.location);
            return;
        }
        if(n.kind==AstNodeKind::ProcedureCommand) {
            std::vector<const AstNode*> tokens;for(const auto& child:n.children) flatten(*child,tokens);
            if(tokens.empty()) return;
            std::vector<std::string> args;
            for(std::size_t i=2;i<tokens.size();++i) args.push_back(tokens[i]->value);
            emit(IrOpcode::CallProcedure,tokens.front()->value,std::move(args),n.location);
            for(const auto& child:n.children) if(child->kind==AstNodeKind::Block) visit(*child);
            return;
        }
        if(n.kind==AstNodeKind::ExpressionStatement) {
            std::vector<const AstNode*> tokens;for(const auto& child:n.children) flatten(*child,tokens);
            lower_expression(tokens);
            if(!tokens.empty()) emit(IrOpcode::EvaluateExpression,{}, {},n.location);
            return;
        }
        for(const auto& child:n.children) visit(*child);
    }
};
} // namespace

IrModule IrBuilder::lower(const Ast& ast,std::vector<Diagnostic>& diagnostics) const {
    const auto first_diagnostic=diagnostics.size();
    if(!ast.valid||!ast.root||ast.root->kind!=AstNodeKind::Program) {
        diagnostics.push_back({DiagnosticSeverity::Error,"I0000",
            "IR generation requires a valid program AST",{}});
        return {};
    }
    Lowerer lowerer{diagnostics,{},0};
    lowerer.visit(*ast.root);
    const auto failed=std::any_of(diagnostics.begin()+static_cast<std::ptrdiff_t>(first_diagnostic),
        diagnostics.end(),[](const Diagnostic& d){return d.severity==DiagnosticSeverity::Error||d.severity==DiagnosticSeverity::Fatal;});
    lowerer.module.valid=!failed;
    return std::move(lowerer.module);
}

std::string_view to_string(IrOpcode opcode) noexcept {
    switch(opcode) {
        case IrOpcode::LoadConstant:return "load_constant";
        case IrOpcode::LoadVariable:return "load_variable";
        case IrOpcode::StoreVariable:return "store_variable";
        case IrOpcode::UnaryOperator:return "unary_operator";
        case IrOpcode::BinaryOperator:return "binary_operator";
        case IrOpcode::CallFunction:return "call_function";
        case IrOpcode::CallProcedure:return "call_procedure";
        case IrOpcode::BeginFunction:return "begin_function";
        case IrOpcode::EndFunction:return "end_function";
        case IrOpcode::BeginControl:return "begin_control";
        case IrOpcode::EndControl:return "end_control";
        case IrOpcode::EvaluateExpression:return "evaluate_expression";
    }
    return "unknown";
}
} // namespace mo2::compiler
