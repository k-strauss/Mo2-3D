#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace mo2 {

/**
 * Fixed-capacity object pool. Storage is allocated once at construction;
 * create/destroy reuse slots without growing the backing store.
 * This pool is single-threaded and does not own objects after destruction.
 */
template <typename T>
class ObjectPool {
    static_assert(std::is_nothrow_destructible_v<T>,
                  "ObjectPool requires a noexcept-destructible type");

    struct Slot {
        alignas(T) std::byte storage[sizeof(T)];
        std::size_t next{npos};
        bool occupied{false};
        static constexpr std::size_t npos = std::numeric_limits<std::size_t>::max();
    };

public:
    explicit ObjectPool(std::size_t capacity) : slots_(capacity), free_head_(capacity == 0 ? Slot::npos : 0) {
        for (std::size_t i = 0; i < capacity; ++i) {
            slots_[i].next = (i + 1 < capacity) ? i + 1 : Slot::npos;
        }
    }

    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;
    ObjectPool(ObjectPool&&) = delete;
    ObjectPool& operator=(ObjectPool&&) = delete;

    ~ObjectPool() { clear(); }

    template <typename... Args>
    T* create(Args&&... args) {
        if (free_head_ == Slot::npos) {
            return nullptr;
        }
        const auto index = free_head_;
        Slot& slot = slots_[index];
        free_head_ = slot.next;
        try {
            T* object = ::new (static_cast<void*>(slot.storage)) T(std::forward<Args>(args)...);
            slot.occupied = true;
            slot.next = Slot::npos;
            ++active_;
            return object;
        } catch (...) {
            slot.next = free_head_;
            free_head_ = index;
            throw;
        }
    }

    bool destroy(T* object) noexcept {
        const auto index = index_of(object);
        if (index == Slot::npos || !slots_[index].occupied) {
            return false;
        }
        Slot& slot = slots_[index];
        std::destroy_at(std::launder(reinterpret_cast<T*>(slot.storage)));
        slot.occupied = false;
        slot.next = free_head_;
        free_head_ = index;
        --active_;
        return true;
    }

    void clear() noexcept {
        for (auto& slot : slots_) {
            if (slot.occupied) {
                std::destroy_at(std::launder(reinterpret_cast<T*>(slot.storage)));
                slot.occupied = false;
            }
        }
        active_ = 0;
        free_head_ = slots_.empty() ? Slot::npos : 0;
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            slots_[i].next = (i + 1 < slots_.size()) ? i + 1 : Slot::npos;
        }
    }

    std::size_t capacity() const noexcept { return slots_.size(); }
    std::size_t active() const noexcept { return active_; }
    std::size_t available() const noexcept { return capacity() - active_; }

private:
    static constexpr std::size_t npos = Slot::npos;

    std::size_t index_of(const T* object) const noexcept {
        if (object == nullptr || slots_.empty()) {
            return npos;
        }
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            if (reinterpret_cast<const void*>(object) ==
                static_cast<const void*>(slots_[i].storage)) {
                return i;
            }
        }
        return npos;
    }

    std::vector<Slot> slots_;
    std::size_t free_head_;
    std::size_t active_{0};
};

} // namespace mo2
