#include "mo2/core/event_bus.hpp"
#include "mo2/core/memory_arena.hpp"
#include "mo2/ecs/ecs_world.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace {
using Clock = std::chrono::steady_clock;

template <typename Work>
void measure(const char* name, std::size_t operations, Work&& work) {
    const auto start = Clock::now();
    const std::uint64_t checksum = work();
    const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    const double ops_per_second = elapsed > 0.0
        ? static_cast<double>(operations) * 1'000'000.0 / elapsed : 0.0;
    std::cout << name << ": " << operations << " operations, "
              << elapsed << " us, " << ops_per_second << " ops/s"
              << ", checksum=" << checksum << '\n';
}
}

int main() {
    constexpr std::size_t iterations = 200'000;

    measure("MemoryArena allocate/reset", iterations, [] {
        mo2::MemoryArena arena(64);
        std::uint64_t checksum = 0;
        for (std::size_t i = 0; i < iterations; ++i) {
            if (i != 0) arena.reset();
            auto* memory = static_cast<std::uint32_t*>(arena.allocate(sizeof(std::uint32_t), alignof(std::uint32_t)));
            if (!memory) return std::uint64_t{0};
            *memory = static_cast<std::uint32_t>(i);
            checksum += *memory;
        }
        return checksum;
    });

    struct CounterComponent { std::uint64_t value{0}; };
    measure("ECS create/component/destroy", iterations, [] {
        mo2::EcsWorld world;
        std::uint64_t checksum = 0;
        for (std::size_t i = 0; i < iterations; ++i) {
            const auto entity = world.create();
            world.emplace<CounterComponent>(entity, CounterComponent{static_cast<std::uint64_t>(i)});
            checksum += world.get<CounterComponent>(entity)->value;
            world.destroy(entity);
        }
        return checksum;
    });

    struct TickEvent { std::uint64_t value; };
    measure("EventBus publish", iterations, [] {
        mo2::EventBus bus;
        std::uint64_t checksum = 0;
        bus.subscribe<TickEvent>([&checksum](const TickEvent& event) { checksum += event.value; });
        for (std::size_t i = 0; i < iterations; ++i)
            bus.publish(TickEvent{static_cast<std::uint64_t>(i)});
        return checksum;
    });

    std::cout << "Informational microbenchmarks only; compare builds on the same machine/toolchain.\n";
    return 0;
}
