#include "mo2/core/memory_arena.hpp"

#include <cstdint>
#include <limits>
#include <new>

namespace mo2 {

MemoryArena::MemoryArena(std::size_t capacity) : storage_(capacity) {}

void* MemoryArena::allocate(std::size_t size, std::size_t alignment) noexcept {
    if (size == 0 || alignment == 0 || (alignment & (alignment - 1)) != 0 ||
        alignment > alignof(std::max_align_t) || storage_.empty()) {
        return nullptr;
    }

    const auto base = reinterpret_cast<std::uintptr_t>(storage_.data());
    if (offset_ > std::numeric_limits<std::uintptr_t>::max() - base) {
        return nullptr;
    }
    const auto current = base + offset_;
    const auto mask = static_cast<std::uintptr_t>(alignment - 1);
    if (current > std::numeric_limits<std::uintptr_t>::max() - mask) {
        return nullptr;
    }
    const auto aligned = (current + mask) & ~mask;
    const auto padding = static_cast<std::size_t>(aligned - current);
    if (padding > storage_.size() - offset_) {
        return nullptr;
    }
    const auto start = offset_ + padding;
    if (size > storage_.size() - start) {
        return nullptr;
    }

    offset_ = start + size;
    return storage_.data() + start;
}

void MemoryArena::reset() noexcept { offset_ = 0; }
std::size_t MemoryArena::capacity() const noexcept { return storage_.size(); }
std::size_t MemoryArena::used() const noexcept { return offset_; }
std::size_t MemoryArena::remaining() const noexcept { return storage_.size() - offset_; }

bool MemoryArena::owns(const void* pointer) const noexcept {
    if (pointer == nullptr || storage_.empty()) {
        return false;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(pointer);
    const auto begin = reinterpret_cast<std::uintptr_t>(storage_.data());
    return address >= begin && address < begin + storage_.size();
}

} // namespace mo2
