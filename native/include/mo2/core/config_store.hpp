#pragma once
#include "mo2/core/result.hpp"
#include <charconv>
#include <cmath>
#include <cstddef>
#include <mutex>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
namespace mo2 {
class ConfigStore {
public:
    void set(std::string key, std::string value) {
        std::lock_guard<std::mutex> lock(mutex_);
        values_[std::move(key)] = std::move(value);
    }
    Result<std::string> get_string(std::string_view key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = values_.find(std::string(key));
        if (it == values_.end()) return Error{ErrorCode::NotFound, "Configuration key was not found", std::string(key)};
        return it->second;
    }
    Result<int> get_int(std::string_view key) const {
        const auto raw = get_string(key);
        if (!raw) return raw.error();
        int value{};
        const char* first = raw.value().data();
        const auto parsed = std::from_chars(first, first + raw.value().size(), value);
        if (parsed.ec != std::errc{} || parsed.ptr != first + raw.value().size())
            return Error{ErrorCode::ParseError, "Configuration value is not a valid integer", std::string(key)};
        return value;
    }
    Result<double> get_double(std::string_view key) const {
        const auto raw = get_string(key);
        if (!raw) return raw.error();
        double value{};
        const char* first = raw.value().data();
        const auto parsed = std::from_chars(first, first + raw.value().size(), value);
        if (parsed.ec != std::errc{} || parsed.ptr != first + raw.value().size() || !std::isfinite(value))
            return Error{ErrorCode::ParseError, "Configuration value is not a finite number", std::string(key)};
        return value;
    }
    Result<bool> get_bool(std::string_view key) const {
        const auto raw = get_string(key);
        if (!raw) return raw.error();
        if (raw.value() == "true" || raw.value() == "1") return true;
        if (raw.value() == "false" || raw.value() == "0") return false;
        return Error{ErrorCode::ParseError, "Configuration value is not a boolean", std::string(key)};
    }
    bool contains(std::string_view key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return values_.find(std::string(key)) != values_.end();
    }
    bool erase(std::string_view key) {
        std::lock_guard<std::mutex> lock(mutex_);
        return values_.erase(std::string(key)) != 0;
    }
    void clear() { std::lock_guard<std::mutex> lock(mutex_); values_.clear(); }
    std::size_t size() const { std::lock_guard<std::mutex> lock(mutex_); return values_.size(); }
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::string> values_;
};
} // namespace mo2
