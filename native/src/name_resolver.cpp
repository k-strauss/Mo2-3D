#include "mo2/compiler/name_resolver.hpp"
#include <algorithm>
#include <unordered_map>
#include <utility>
namespace mo2::compiler { namespace {
using Scope=std::unordered_map<std::string,ResolvedSymbol>;
struct Resolver {
 std::vector<Diagnostic>& diagnostics; std::vector<Scope> scopes{1}; Scope functions; NameResolutionResult result;
 void error(const char* code,std::string msg,SourceLocation loc){diagnostics.push_back({DiagnosticSeverity::Error,code,std::move(msg),loc});}
 void flatten(const AstNode& n,std::vector<const AstNode*>& out) const {if(n.kind==AstNodeKind::Group){for(const auto& c:n.children)flatten(*c,out);}else out.push_back(&n);}
 std::string function_name(const AstNode& n) const {
  bool bang=false; for(const auto& c:n.children){if(c->kind==AstNodeKind::Operator&&c->value=="!"){bang=true;continue;} if(bang&&c->kind==AstNodeKind::Identifier)return c->value;} return {};
 }
 void collect_functions(const AstNode& n){
  if(n.kind==AstNodeKind::FunctionDefinition){auto name=function_name(n);if(!name.empty()){auto [it,ok]=functions.emplace(name,ResolvedSymbol{name,SymbolKind::Function,n.location,0});(void)it;if(!ok)error("N0002","function '"+name+"' is already declared",n.location);}}
  for(const auto& c:n.children)collect_functions(*c);
 }
 ResolvedSymbol* find_variable(const std::string& name){for(auto it=scopes.rbegin();it!=scopes.rend();++it){auto f=it->find(name);if(f!=it->end())return &f->second;}return nullptr;}
 void inspect_ref(const AstNode& n){
  if(n.kind==AstNodeKind::VariableReference){auto name=n.value.size()>1?n.value.substr(1):std::string{};if(name.empty())error("N0003","empty variable reference",n.location);else if(!find_variable(name))error("N0004","variable '$"+name+"' is not declared in this scope",n.location);else ++result.resolved_variable_references;return;}
  for(const auto& c:n.children)inspect_ref(*c);
 }
 void visit(const AstNode& n){
  if(n.kind==AstNodeKind::Block){scopes.emplace_back();for(const auto& c:n.children)visit(*c);scopes.pop_back();return;}
  if(n.kind==AstNodeKind::VariableAssignment){
   std::vector<const AstNode*> t;for(const auto& c:n.children)flatten(*c,t);
   if(t.size()<3||t[0]->kind!=AstNodeKind::Identifier||t[1]->value!="<<"){error("N0001","malformed variable assignment",n.location);return;}
   const auto& name=t[0]->value;
   if(scopes.back().contains(name))error("N0005","variable '"+name+"' is already declared in this scope",t[0]->location);
   else {ResolvedSymbol s{name,SymbolKind::Variable,t[0]->location,scopes.size()-1};scopes.back().emplace(name,s);result.symbols.push_back(s);++result.declared_variables;}
   for(std::size_t i=2;i<t.size();++i)if(t[i]->kind==AstNodeKind::VariableReference)inspect_ref(*t[i]);
   return;
  }
  if(n.kind==AstNodeKind::FunctionDefinition){for(const auto& c:n.children)if(c->kind==AstNodeKind::Block)visit(*c);return;}
  std::vector<const AstNode*> direct;for(const auto& c:n.children)direct.push_back(c.get());
  for(std::size_t i=0;i+1<direct.size();++i)if(direct[i]->kind==AstNodeKind::Identifier&&direct[i+1]->kind==AstNodeKind::Group&&direct[i+1]->value=="("&&functions.contains(direct[i]->value))++result.resolved_function_calls;
  for(const auto& c:n.children){if(c->kind==AstNodeKind::VariableReference)inspect_ref(*c);else visit(*c);}
 }
};
}
NameResolutionResult NameResolver::resolve(const Ast& ast,std::vector<Diagnostic>& diagnostics) const {
 if(!ast.valid||!ast.root||ast.root->kind!=AstNodeKind::Program){diagnostics.push_back({DiagnosticSeverity::Error,"N0000","name resolution requires a valid program AST",{}});return {};}
 Resolver r{diagnostics,std::vector<Scope>(1),{},{}};r.collect_functions(*ast.root);r.result.declared_functions=r.functions.size();
 for(const auto& entry:r.functions)r.result.symbols.push_back(entry.second);
 r.visit(*ast.root);
 r.result.success=std::none_of(diagnostics.begin(),diagnostics.end(),[](const Diagnostic& d){return d.severity==DiagnosticSeverity::Error||d.severity==DiagnosticSeverity::Fatal;});
 return r.result;
}
std::string_view to_string(SymbolKind k) noexcept {switch(k){case SymbolKind::Variable:return "variable";case SymbolKind::Function:return "function";}return "unknown";}
} // namespace mo2::compiler
