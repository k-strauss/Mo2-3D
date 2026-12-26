#include "mo2/scripting/script_runtime.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
#include <stdexcept>

namespace mo2::scripting {
namespace {
bool valid_name(const std::string& value) {
    return !value.empty() && value.size() <= 128 &&
        std::all_of(value.begin(), value.end(), [](unsigned char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
        });
}
}
ScriptExecutionContext::ScriptExecutionContext(std::size_t budget) noexcept : remaining_steps_(budget) {}
bool ScriptExecutionContext::consume_steps(std::size_t count) noexcept {
    if (count > remaining_steps_) { remaining_steps_ = 0; exhausted_ = true; return false; }
    remaining_steps_ -= count; return true;
}
std::size_t ScriptExecutionContext::remaining_steps() const noexcept { return remaining_steps_; }
bool ScriptExecutionContext::exhausted() const noexcept { return exhausted_; }

bool ScriptRuntime::register_function(const std::string& module, const std::string& name,
    std::size_t min_args, std::size_t max_args, ScriptNativeFunction function, std::string& error) {
    error.clear();
    if (!valid_name(module) || !valid_name(name) || !function || min_args > max_args) {
        error = "Invalid script module, function name, argument range or callback."; return false;
    }
    std::lock_guard lock(mutex_);
    if (functions_.count(name)) { error = "Script function is already registered: " + name; return false; }
    functions_.emplace(name, Entry{ScriptFunctionInfo{module, name, min_args, max_args}, std::move(function)});
    return true;
}
bool ScriptRuntime::unregister_module(const std::string& module) {
    std::lock_guard lock(mutex_);
    bool removed = false;
    for (auto it = functions_.begin(); it != functions_.end();) {
        if (it->second.info.module == module) { it = functions_.erase(it); removed = true; }
        else ++it;
    }
    return removed;
}
bool ScriptRuntime::call(const std::string& name, const std::vector<ScriptValue>& args,
    ScriptValue& result, std::string& error, const ScriptLimits& limits) const {
    error.clear();
    if (args.size() > limits.max_arguments) { error = "Script argument limit exceeded."; return false; }
    for (const auto& value : args) {
        if (const auto* text = std::get_if<std::string>(&value); text && text->size() > limits.max_string_bytes) {
            error = "Script string size limit exceeded."; return false;
        }
        if (const auto* number = std::get_if<double>(&value); number && !std::isfinite(*number)) {
            error = "Script numeric argument must be finite."; return false;
        }
    }
    Entry entry;
    {
        std::lock_guard lock(mutex_);
        const auto found = functions_.find(name);
        if (found == functions_.end()) { error = "Script function is not registered: " + name; return false; }
        entry = found->second;
    }
    if (args.size() < entry.info.min_arguments || args.size() > entry.info.max_arguments) {
        error = "Script function argument count is outside its declared range."; return false;
    }
    ScriptExecutionContext context(limits.max_steps);
    try {
        ScriptValue value = entry.function(args, context);
        if (context.exhausted()) {
            error = "Script execution budget exhausted."; return false;
        }
        if (const auto* text = std::get_if<std::string>(&value); text && text->size() > limits.max_string_bytes) {
            error = "Script result string size limit exceeded."; return false;
        }
        if (const auto* number = std::get_if<double>(&value); number && !std::isfinite(*number)) {
            error = "Script result number must be finite."; return false;
        }
        result = std::move(value);
        return true;
    } catch (const std::exception& exception) {
        error = std::string("Script native function threw: ") + exception.what();
    } catch (...) {
        error = "Script native function threw an unknown exception.";
    }
    return false;
}
std::vector<ScriptFunctionInfo> ScriptRuntime::functions() const {
    std::lock_guard lock(mutex_);
    std::vector<ScriptFunctionInfo> result;
    result.reserve(functions_.size());
    for (const auto& item : functions_) result.push_back(item.second.info);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return result;
}
} // namespace mo2::scripting
