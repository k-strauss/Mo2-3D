#pragma once

#include <cstddef>
#include <vector>

namespace mo2 {

/**
 * Bounded, resettable arena for short-lived native allocations.
 * Allocations are aligned up to alignof(std::max_align_t).
 * The arena is intentionally single-threaded; callers must not retain
 * pointers after reset() or destruction.
 */
class MemoryArena {
public:
    explicit MemoryArena(std::size_t capacity);

    MemoryArena(const MemoryArena&) = delete;
    MemoryArena& operator=(const MemoryArena&) = delete;
    MemoryArena(MemoryArena&&) = delete;
    MemoryArena& operator=(MemoryArena&&) = delete;

    void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept;
    void reset() noexcept;

    std::size_t capacity() const noexcept;
    std::size_t used() const noexcept;
    std::size_t remaining() const noexcept;
    bool owns(const void* pointer) const noexcept;

private:
    std::vector<std::byte> storage_;
    std::size_t offset_{0};
};

} // namespace mo2
