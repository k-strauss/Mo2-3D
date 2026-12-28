#include "mo2/compiler/type_checker.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <unordered_map>

namespace mo2::compiler {
namespace {
using Scope = std::unordered_map<std::string, SymbolInfo>;

bool numeric(ValueType t) { return t == ValueType::Integer || t == ValueType::Float; }
ValueType promote(ValueType a, ValueType b) {
    if (!numeric(a) || !numeric(b)) return ValueType::Unknown;
    return a == ValueType::Float || b == ValueType::Float ? ValueType::Float : ValueType::Integer;
}
bool compatible(ValueType a, ValueType b) {
    return a == b || (numeric(a) && numeric(b)) || a == ValueType::Unknown || b == ValueType::Unknown;
}
bool is_decimal(const std::string& value) {
    return value.find_first_of(".eE") != std::string::npos;
}
struct Checker {
    std::vector<Diagnostic>& diagnostics;
    std::vector<Scope> scopes{1};
    TypeCheckResult result;

    void error(const char* code, const std::string& message, SourceLocation loc) {
        diagnostics.push_back({DiagnosticSeverity::Error, code, message, loc});
    }
    SymbolInfo* lookup(const std::string& name) {
        for (auto it=scopes.rbegin(); it!=scopes.rend(); ++it) {
            auto found=it->find(name);
            if(found!=it->end()) return &found->second;
        }
        return nullptr;
    }
    void flatten(const AstNode& n, std::vector<const AstNode*>& out) {
        if(n.kind==AstNodeKind::Group) {
            for(const auto& child:n.children) flatten(*child,out);
        } else out.push_back(&n);
    }
    ValueType infer(const std::vector<const AstNode*>& expr) {
        std::vector<ValueType> values;
        std::vector<std::string> ops;
        for(const auto* n:expr) {
            switch(n->kind) {
                case AstNodeKind::NumberLiteral:
                    values.push_back(is_decimal(n->value)?ValueType::Float:ValueType::Integer); break;
                case AstNodeKind::StringLiteral: values.push_back(ValueType::String); break;
                case AstNodeKind::VariableReference: {
                    const auto name=n->value.size()>1?n->value.substr(1):std::string{};
                    auto* symbol=lookup(name);
                    if(!symbol) error("T0002","variable '$"+name+"' is not declared before use",n->location);
                    else { values.push_back(symbol->type); ++result.checked_references; }
                    break;
                }
                case AstNodeKind::Identifier:
                    if(n->value=="true" || n->value=="false") values.push_back(ValueType::Boolean);
                    break;
                case AstNodeKind::Operator: ops.push_back(n->value); break;
                default: break;
            }
        }
        if(values.empty()) return ValueType::Unknown;
        if(ops.empty()) return values.front();
        if(values.size()!=ops.size()+1) {
            error("T0003","expression has an unsupported or incomplete operator structure",
                  expr.empty()?SourceLocation{}:expr.front()->location);
            return ValueType::Unknown;
        }
        ValueType current=values.front();
        for(std::size_t i=0;i<ops.size();++i) {
            const auto& op=ops[i]; const auto rhs=values[i+1];
            if(op=="+" && current==ValueType::String && rhs==ValueType::String) current=ValueType::String;
            else if(op=="+" || op=="-" || op=="*" || op=="/" || op=="%") {
                if(!numeric(current)||!numeric(rhs)) {
                    error("T0004","arithmetic operator '"+op+"' requires numeric operands",
                          expr[std::min(i,expr.size()-1)]->location);
                    current=ValueType::Unknown;
                } else current=promote(current,rhs);
            } else if(op=="==" || op=="!=" || op=="<" || op=="<=" || op==">" || op==">=") {
                if(!compatible(current,rhs)) error("T0005","comparison uses incompatible operand types",
                    expr[std::min(i,expr.size()-1)]->location);
                current=ValueType::Boolean;
            } else if(op=="&&" || op=="||") {
                if(current!=ValueType::Boolean || rhs!=ValueType::Boolean)
                    error("T0006","logical operator '"+op+"' requires boolean operands",
                          expr[std::min(i,expr.size()-1)]->location);
                current=ValueType::Boolean;
            } else if(op=="!") {
                if(rhs!=ValueType::Boolean) error("T0007","logical negation requires a boolean operand",
                    expr[std::min(i,expr.size()-1)]->location);
                current=ValueType::Boolean;
            } else current=ValueType::Unknown;
        }
        return current;
    }
    void visit(const AstNode& n) {
        if(n.kind==AstNodeKind::Block) {
            scopes.emplace_back();
            for(const auto& c:n.children) visit(*c);
            scopes.pop_back();
            return;
        }
        if(n.kind==AstNodeKind::VariableAssignment) {
            std::vector<const AstNode*> flat;
            for(const auto& c:n.children) flatten(*c,flat);
            if(flat.size()<3 || flat[0]->kind!=AstNodeKind::Identifier ||
               flat[1]->value!="<<") {
                error("T0001","malformed variable assignment",n.location); return;
            }
            const auto name=flat[0]->value;
            std::vector<const AstNode*> expr(flat.begin()+2,flat.end());
            const auto type=infer(expr);
            if(type==ValueType::Void) error("T0008","a variable cannot have type void",n.location);
            auto it=scopes.back().find(name);
            if(it!=scopes.back().end() && !compatible(it->second.type,type))
                error("T0009","assignment changes variable '"+name+"' from "+
                      std::string(to_string(it->second.type))+" to "+std::string(to_string(type)),n.location);
            else scopes.back()[name]=SymbolInfo{name,type,flat[0]->location};
            ++result.checked_assignments;
            return;
        }
        for(const auto& c:n.children) visit(*c);
    }
};
} // namespace

TypeCheckResult TypeChecker::check(const Ast& ast, std::vector<Diagnostic>& diagnostics) const {
    if(!ast.valid || !ast.root || ast.root->kind!=AstNodeKind::Program) {
        diagnostics.push_back({DiagnosticSeverity::Error,"T0000",
            "type checking requires a valid program AST",{}});
        return {};
    }
    Checker checker{diagnostics,std::vector<Scope>(1),{}};
    checker.visit(*ast.root);
    for(const auto& scope:checker.scopes)
        for(const auto& entry:scope) checker.result.symbols.push_back(entry.second);
    checker.result.success=std::none_of(diagnostics.begin(),diagnostics.end(),
        [](const Diagnostic& d){return d.severity==DiagnosticSeverity::Error ||
                                      d.severity==DiagnosticSeverity::Fatal;});
    return checker.result;
}

std::string_view to_string(ValueType type) noexcept {
    switch(type) {
        case ValueType::Unknown: return "unknown";
        case ValueType::Void: return "void";
        case ValueType::Boolean: return "bool";
        case ValueType::Integer: return "int";
        case ValueType::Float: return "float";
        case ValueType::String: return "string";
    }
    return "unknown";
}
} // namespace mo2::compiler
