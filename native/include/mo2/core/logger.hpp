#pragma once
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
namespace mo2 {
enum class LogLevel : std::uint8_t { Trace, Debug, Info, Warning, Error, Critical, Off };
struct LogRecord { LogLevel level{LogLevel::Info}; std::string message; std::string category; };
class Logger {
public:
    using Sink = std::function<void(const LogRecord&)>;
    using SinkId = std::uint64_t;
    void set_level(LogLevel level) { std::lock_guard<std::mutex> lock(mutex_); level_ = level; }
    LogLevel level() const { std::lock_guard<std::mutex> lock(mutex_); return level_; }
    SinkId add_sink(Sink sink) {
        if (!sink) return 0;
        std::lock_guard<std::mutex> lock(mutex_);
        if (next_id_ == 0) return 0;
        const SinkId id = next_id_++;
        sinks_.push_back({id, std::move(sink)});
        return id;
    }
    bool remove_sink(SinkId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto it = sinks_.begin(); it != sinks_.end(); ++it) {
            if (it->first == id) { sinks_.erase(it); return true; }
        }
        return false;
    }
    bool log(LogLevel level, std::string message, std::string category = {}) const {
        std::vector<Sink> callbacks;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (level_ == LogLevel::Off || level < level_) return false;
            callbacks.reserve(sinks_.size());
            for (const auto& entry : sinks_) callbacks.push_back(entry.second);
        }
        const LogRecord record{level, std::move(message), std::move(category)};
        for (const auto& callback : callbacks) callback(record);
        return !callbacks.empty();
    }
    std::size_t sink_count() const { std::lock_guard<std::mutex> lock(mutex_); return sinks_.size(); }
private:
    mutable std::mutex mutex_;
    LogLevel level_{LogLevel::Info};
    SinkId next_id_{1};
    std::vector<std::pair<SinkId, Sink>> sinks_;
};
} // namespace mo2
