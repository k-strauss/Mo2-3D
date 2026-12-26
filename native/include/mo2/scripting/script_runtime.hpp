#pragma once
#include <cstddef>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace mo2::scripting {
using ScriptValue = std::variant<std::monostate, bool, double, std::string>;

struct ScriptLimits {
    std::size_t max_arguments{64};
    std::size_t max_string_bytes{1024 * 1024};
    std::size_t max_steps{10000};
};

class ScriptExecutionContext {
public:
    explicit ScriptExecutionContext(std::size_t step_budget) noexcept;
    bool consume_steps(std::size_t count = 1) noexcept;
    std::size_t remaining_steps() const noexcept;
    bool exhausted() const noexcept;
private:
    std::size_t remaining_steps_;
    bool exhausted_{false};
};

using ScriptNativeFunction = std::function<ScriptValue(
    const std::vector<ScriptValue>&, ScriptExecutionContext&)>;

struct ScriptFunctionInfo {
    std::string module;
    std::string name;
    std::size_t min_arguments{0};
    std::size_t max_arguments{0};
};

class ScriptRuntime {
public:
    bool register_function(const std::string& module, const std::string& name,
                           std::size_t min_arguments, std::size_t max_arguments,
                           ScriptNativeFunction function, std::string& error);
    bool unregister_module(const std::string& module);
    bool call(const std::string& name, const std::vector<ScriptValue>& arguments,
              ScriptValue& result, std::string& error,
              const ScriptLimits& limits = {}) const;
    std::vector<ScriptFunctionInfo> functions() const;

private:
    struct Entry { ScriptFunctionInfo info; ScriptNativeFunction function; };
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Entry> functions_;
};
} // namespace mo2::scripting
