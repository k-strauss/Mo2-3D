#include "mo2/compiler/name_resolver.hpp"
#include <cassert>
#include <iostream>
using namespace mo2::compiler;
int main(){
 CompilerContext c;
 auto id=c.add_source("names.mo2",R"(
score << 10;
!heal : {
 bonus << $score;
 if : $bonus > 0 {
  result << $bonus;
 }
}
)");
 std::vector<Diagnostic>d;auto ast=AstBuilder{}.build(c,id,d);assert(ast.valid&&d.empty());
 auto r=NameResolver{}.resolve(ast,d);assert(r.success);assert(r.declared_variables==3);assert(r.declared_functions==1);assert(r.resolved_variable_references==2);assert(d.empty());
 auto badid=c.add_source("bad.mo2","value << $missing;\nvalue << 2;\n!heal : {}\n!heal : {}");
 d.clear();auto badast=AstBuilder{}.build(c,badid,d);assert(badast.valid);auto bad=NameResolver{}.resolve(badast,d);assert(!bad.success&&!d.empty());
 auto sid=c.add_source("scope.mo2","if : true { inside << 1; }\noutside << $inside;");
 d.clear();auto sast=AstBuilder{}.build(c,sid,d);assert(sast.valid);auto sr=NameResolver{}.resolve(sast,d);assert(!sr.success);
 std::cout<<"Mo2-3D name resolver tests passed\n";
}
