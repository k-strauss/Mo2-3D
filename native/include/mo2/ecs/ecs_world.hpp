#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <typeindex>
#include <type_traits>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mo2 {

/** Stable ECS entity handle. Generation changes when a slot is recycled. */
struct EcsEntity {
    std::uint32_t index{0};
    std::uint32_t generation{0};

    friend constexpr bool operator==(EcsEntity, EcsEntity) noexcept = default;
};

struct EcsEntityHash {
    std::size_t operator()(EcsEntity entity) const noexcept {
        const auto packed = (static_cast<std::uint64_t>(entity.generation) << 32U) |
                            static_cast<std::uint64_t>(entity.index);
        return std::hash<std::uint64_t>{}(packed);
    }
};

/**
 * First native Entity Component System slice.
 * Entity handles are generation-checked; component storage is sparse and
 * type-erased at the World boundary. This initial implementation is
 * single-threaded and does not promise stable component addresses across
 * container rehashes.
 */
class EcsWorld {
    struct EntitySlot {
        std::uint32_t generation{1};
        bool alive{false};
        std::uint32_t next_free{UINT32_MAX};
    };

    struct IStorage {
        virtual ~IStorage() = default;
        virtual void erase(std::uint32_t entity_index) noexcept = 0;
        virtual void clear() noexcept = 0;
    };

    template <typename T>
    struct Storage final : IStorage {
        std::unordered_map<std::uint32_t, T> values;
        void erase(std::uint32_t index) noexcept override { values.erase(index); }
        void clear() noexcept override { values.clear(); }
    };

public:
    EcsWorld() = default;
    EcsWorld(const EcsWorld&) = delete;
    EcsWorld& operator=(const EcsWorld&) = delete;

    EcsEntity create() {
        if (free_head_ != UINT32_MAX) {
            const auto index = free_head_;
            free_head_ = slots_[index].next_free;
            slots_[index].next_free = UINT32_MAX;
            slots_[index].alive = true;
            ++alive_count_;
            return {index, slots_[index].generation};
        }
        if (slots_.size() >= static_cast<std::size_t>(UINT32_MAX)) {
            throw std::length_error("ECS entity capacity exhausted");
        }
        const auto index = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back(EntitySlot{});
        slots_.back().alive = true;
        ++alive_count_;
        return {index, slots_.back().generation};
    }

    bool destroy(EcsEntity entity) noexcept {
        if (!valid(entity)) return false;
        for (auto& entry : storages_) entry.second->erase(entity.index);
        auto& slot = slots_[entity.index];
        slot.alive = false;
        if (slot.generation == UINT32_MAX) {
            // Retire wrapped slots rather than allowing stale handles to revive.
            slot.generation = 0;
        } else {
            ++slot.generation;
            slot.next_free = free_head_;
            free_head_ = entity.index;
        }
        --alive_count_;
        return true;
    }

    bool valid(EcsEntity entity) const noexcept {
        return entity.index < slots_.size() &&
               slots_[entity.index].alive &&
               slots_[entity.index].generation == entity.generation;
    }

    std::size_t entity_count() const noexcept { return alive_count_; }

    template <typename T, typename... Args>
    T& emplace(EcsEntity entity, Args&&... args) {
        static_assert(std::is_object_v<T> && !std::is_array_v<T>);
        if (!valid(entity)) throw std::invalid_argument("ECS entity is not alive");
        auto& values = storage<T>().values;
        auto result = values.try_emplace(entity.index, std::forward<Args>(args)...);
        if (!result.second) throw std::logic_error("ECS component already exists");
        return result.first->second;
    }

    template <typename T>
    T* get(EcsEntity entity) noexcept {
        if (!valid(entity)) return nullptr;
        auto* values = find_storage<T>();
        if (!values) return nullptr;
        const auto found = values->values.find(entity.index);
        return found == values->values.end() ? nullptr : &found->second;
    }

    template <typename T>
    const T* get(EcsEntity entity) const noexcept {
        if (!valid(entity)) return nullptr;
        const auto* values = find_storage<T>();
        if (!values) return nullptr;
        const auto found = values->values.find(entity.index);
        return found == values->values.end() ? nullptr : &found->second;
    }

    template <typename T>
    bool has(EcsEntity entity) const noexcept { return get<T>(entity) != nullptr; }

    template <typename T>
    bool remove(EcsEntity entity) noexcept {
        if (!valid(entity)) return false;
        auto* values = find_storage<T>();
        return values && values->values.erase(entity.index) != 0;
    }

    void clear() noexcept {
        for (auto& entry : storages_) entry.second->clear();
        slots_.clear();
        free_head_ = UINT32_MAX;
        alive_count_ = 0;
    }

private:
    template <typename T>
    Storage<T>& storage() {
        const std::type_index key(typeid(T));
        const auto found = storages_.find(key);
        if (found != storages_.end()) return static_cast<Storage<T>&>(*found->second);
        auto created = std::make_unique<Storage<T>>();
        auto* result = created.get();
        storages_.emplace(key, std::move(created));
        return *result;
    }

    template <typename T>
    Storage<T>* find_storage() noexcept {
        const auto found = storages_.find(std::type_index(typeid(T)));
        return found == storages_.end() ? nullptr : static_cast<Storage<T>*>(found->second.get());
    }

    template <typename T>
    const Storage<T>* find_storage() const noexcept {
        const auto found = storages_.find(std::type_index(typeid(T)));
        return found == storages_.end() ? nullptr : static_cast<const Storage<T>*>(found->second.get());
    }

    std::vector<EntitySlot> slots_;
    std::uint32_t free_head_{UINT32_MAX};
    std::unordered_map<std::type_index, std::unique_ptr<IStorage>> storages_;
    std::size_t alive_count_{0};
};

} // namespace mo2
