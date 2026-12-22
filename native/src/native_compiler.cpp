#include "mo2/compiler/native_compiler.hpp"

#include <cerrno>
#include <fstream>
#include <system_error>
#include <utility>
#include <vector>

#if defined(_WIN32)
#  include <process.h>
#else
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <unistd.h>
#endif

namespace mo2::compiler {
namespace {
void add_error(std::vector<Diagnostic>& diagnostics,const char* code,
               const std::string& message) {
    diagnostics.push_back({DiagnosticSeverity::Error,code,message,{}});
}

int run_process(const std::vector<std::string>& arguments) {
    if(arguments.empty()) return -1;
    std::vector<char*> argv;
    argv.reserve(arguments.size()+1);
    for(const auto& argument:arguments)
        argv.push_back(const_cast<char*>(argument.c_str()));
    argv.push_back(nullptr);

#if defined(_WIN32)
    const auto status=_spawnvp(_P_WAIT,argv.front(),argv.data());
    return status<0?-1:static_cast<int>(status);
#else
    const pid_t child=fork();
    if(child<0) return -1;
    if(child==0) {
        execvp(argv.front(),argv.data());
        _exit(127);
    }
    int status=0;
    while(waitpid(child,&status,0)<0) {
        if(errno==EINTR) continue;
        return -1;
    }
    if(WIFEXITED(status)) return WEXITSTATUS(status);
    if(WIFSIGNALED(status)) return 128+WTERMSIG(status);
    return -1;
#endif
}
} // namespace

NativeCompileResult NativeCompiler::compile(const IrModule& module,
                                             const NativeCompileOptions& options) const {
    NativeCompileResult result;
    result.output_path=options.output_path;
    if(options.clang_executable.empty()) {
        add_error(result.diagnostics,"N0000","clang executable path must not be empty");
        return result;
    }
    if(options.output_path.empty()) {
        add_error(result.diagnostics,"N0001","native output path must be provided");
        return result;
    }
    if(options.optimization_level<0||options.optimization_level>3) {
        add_error(result.diagnostics,"N0002","optimization level must be between 0 and 3");
        return result;
    }

    result.llvm_ir_path=options.llvm_ir_path;
    if(result.llvm_ir_path.empty()) {
        result.llvm_ir_path=options.output_path;
        result.llvm_ir_path.replace_extension(".ll");
    }
    if(result.llvm_ir_path==result.output_path) {
        add_error(result.diagnostics,"N0003","LLVM IR and executable output paths must be different");
        return result;
    }

    LlvmCodegenOptions codegen_options;
    codegen_options.module_name=options.output_path.stem().string();
    codegen_options.target_triple=options.target_triple;
    const auto generated=LlvmCodeGenerator{}.generate(module,codegen_options);
    if(!generated.success) {
        result.diagnostics=generated.diagnostics;
        return result;
    }

    std::error_code filesystem_error;
    if(!result.llvm_ir_path.parent_path().empty())
        std::filesystem::create_directories(result.llvm_ir_path.parent_path(),filesystem_error);
    if(filesystem_error) {
        add_error(result.diagnostics,"N0004","cannot create LLVM IR output directory: "+filesystem_error.message());
        return result;
    }
    if(!options.output_path.parent_path().empty())
        std::filesystem::create_directories(options.output_path.parent_path(),filesystem_error);
    if(filesystem_error) {
        add_error(result.diagnostics,"N0004","cannot create executable output directory: "+filesystem_error.message());
        return result;
    }

    {
        std::ofstream file(result.llvm_ir_path,std::ios::binary|std::ios::trunc);
        if(!file) {
            add_error(result.diagnostics,"N0004","cannot open LLVM IR output file");
            return result;
        }
        file<<generated.ir_text;
        if(!file) {
            add_error(result.diagnostics,"N0004","failed while writing LLVM IR output file");
            return result;
        }
    }

    std::vector<std::string> command;
    command.push_back(options.clang_executable);
    command.insert(command.end(),options.additional_arguments.begin(),options.additional_arguments.end());
    command.push_back("-x");
    command.push_back("ir");
    command.push_back(result.llvm_ir_path.string());
    command.push_back("-x");
    command.push_back("none");
    for(const auto& input:options.link_inputs) command.push_back(input.string());
    if(!options.target_triple.empty()) {
        command.push_back("-target");
        command.push_back(options.target_triple);
    }
    command.push_back("-O"+std::to_string(options.optimization_level));
    command.push_back("-o");
    command.push_back(options.output_path.string());

    result.exit_code=run_process(command);
    if(result.exit_code!=0) {
        add_error(result.diagnostics,"N0005",
            result.exit_code<0
                ? "failed to start clang; verify that the executable is installed and available"
                : "clang failed to produce the native executable (exit code "+std::to_string(result.exit_code)+")");
        return result;
    }
    if(!std::filesystem::exists(options.output_path,filesystem_error) || filesystem_error) {
        add_error(result.diagnostics,"N0006","clang reported success but the executable output file is missing");
        return result;
    }
    result.success=true;
    return result;
}
} // namespace mo2::compiler
