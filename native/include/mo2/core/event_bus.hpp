#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mo2 {

/**
 * A small typed event bus.
 *
 * Publishing takes a snapshot of listeners under the mutex and invokes the
 * callbacks after releasing it. This permits callbacks to subscribe,
 * unsubscribe, or publish other events without deadlocking the bus.
 *
 * If a listener is removed while a publish is already in progress, that
 * publish may still invoke its copied callback once (snapshot semantics).
 * Callbacks for concurrent publishes may execute concurrently.
 */
class EventBus {
public:
    using SubscriptionId = std::uint64_t;

    EventBus() = default;
    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;

    template<class Event, class Callback>
    SubscriptionId subscribe(Callback&& callback) {
        std::function<void(const Event&)> listener(std::forward<Callback>(callback));
        if (!listener) {
            throw std::invalid_argument("event listener must be callable");
        }

        std::lock_guard<std::mutex> lock(mutex_);
        if (next_id_ == 0 || next_id_ == std::numeric_limits<SubscriptionId>::max()) {
            throw std::overflow_error("event subscription id space exhausted");
        }

        const SubscriptionId id = next_id_++;
        listeners_[std::type_index(typeid(Event))].push_back(
            Listener{id, [fn = std::move(listener)](const void* event) {
                fn(*static_cast<const Event*>(event));
            }});
        return id;
    }

    bool unsubscribe(SubscriptionId id) {
        if (id == 0) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto bucket = listeners_.begin(); bucket != listeners_.end(); ++bucket) {
            auto& entries = bucket->second;
            const auto found = std::find_if(entries.begin(), entries.end(),
                [id](const Listener& listener) { return listener.id == id; });
            if (found != entries.end()) {
                entries.erase(found);
                if (entries.empty()) listeners_.erase(bucket);
                return true;
            }
        }
        return false;
    }

    template<class Event>
    std::size_t publish(const Event& event) const {
        std::vector<std::function<void(const void*)>> callbacks;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto found = listeners_.find(std::type_index(typeid(Event)));
            if (found == listeners_.end()) return 0;
            callbacks.reserve(found->second.size());
            for (const auto& listener : found->second) callbacks.push_back(listener.invoke);
        }

        for (const auto& callback : callbacks) callback(&event);
        return callbacks.size();
    }

    template<class Event>
    std::size_t subscriber_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = listeners_.find(std::type_index(typeid(Event)));
        return found == listeners_.end() ? 0 : found->second.size();
    }

    std::size_t subscriber_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::size_t count = 0;
        for (const auto& bucket : listeners_) count += bucket.second.size();
        return count;
    }

    void clear() noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        listeners_.clear();
    }

private:
    struct Listener {
        SubscriptionId id;
        std::function<void(const void*)> invoke;
    };

    mutable std::mutex mutex_;
    std::unordered_map<std::type_index, std::vector<Listener>> listeners_;
    SubscriptionId next_id_{1};
};

} // namespace mo2
