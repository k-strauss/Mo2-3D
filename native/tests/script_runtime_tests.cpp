#include "mo2/scripting/script_runtime.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
int main() {
 using namespace mo2::scripting;
 ScriptRuntime runtime; std::string error; ScriptValue result;
 assert(runtime.register_function("math","sum",2,2,
  [](const std::vector<ScriptValue>& a, ScriptExecutionContext& c)->ScriptValue {
   if (!c.consume_steps(2)) throw std::runtime_error("budget");
   return std::get<double>(a[0])+std::get<double>(a[1]);
  },error));
 assert(!runtime.register_function("other","sum",0,0,[](const auto&,auto&){return ScriptValue{};},error));
 assert(runtime.call("sum",{2.0,3.0},result,error)); assert(std::get<double>(result)==5.0);
 assert(!runtime.call("missing",{},result,error));
 assert(!runtime.call("sum",{2.0},result,error));
 assert(!runtime.call("sum",{INFINITY,1.0},result,error));
 ScriptLimits small; small.max_string_bytes=3;
 assert(runtime.register_function("text","echo",1,1,[](const auto& a,auto&){return a[0];},error));
 assert(!runtime.call("echo",{std::string("long")},result,error,small));
 assert(runtime.register_function("bad","explode",0,0,[](const auto&,auto&)->ScriptValue{throw std::runtime_error("expected");},error));
 assert(!runtime.call("explode",{},result,error));
 assert(runtime.unregister_module("math")); assert(!runtime.call("sum",{1.0,2.0},result,error));
 assert(runtime.functions().size()==2);
 ScriptExecutionContext budget(1); assert(!budget.consume_steps(2)); assert(budget.remaining_steps()==0);
 std::cout<<"Script runtime tests passed.\n";
}
