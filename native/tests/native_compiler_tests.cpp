#include "mo2/compiler/native_compiler.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

using namespace mo2::compiler;

int main() {
    const auto root=std::filesystem::temp_directory_path()/"mo2_phase70_native_compiler_test";
    std::error_code ec;
    std::filesystem::remove_all(root,ec);
    std::filesystem::create_directories(root);

    IrModule module;
    module.valid=true;
    module.instructions={
        {IrOpcode::LoadConstant,"%t0",{"42"},{}},
        {IrOpcode::StoreVariable,{},{"answer"},{}}
    };

    NativeCompileOptions options;
    options.clang_executable="mo2-clang-does-not-exist-phase70";
    options.output_path=root/"game_binary";
    options.llvm_ir_path=root/"game.ll";
    const auto result=NativeCompiler{}.compile(module,options);
    assert(!result.success);
    assert(!result.diagnostics.empty());
    assert(std::filesystem::exists(options.llvm_ir_path));
    assert(!std::filesystem::exists(options.output_path));

    auto invalid_options=options;
    invalid_options.optimization_level=4;
    const auto invalid=NativeCompiler{}.compile(module,invalid_options);
    assert(!invalid.success);
    assert(invalid.diagnostics.front().code=="N0002");

    const auto bad_module=NativeCompiler{}.compile(IrModule{},options);
    assert(!bad_module.success);
    assert(!bad_module.diagnostics.empty());

    std::filesystem::remove_all(root,ec);
    std::cout<<"Mo2-3D native compiler pipeline tests passed\n";
}
