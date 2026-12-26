#include "mo2/core/event_bus.hpp"
#include "mo2/core/memory_arena.hpp"
#include "mo2/ecs/ecs_world.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <system_error>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

struct Options {
    std::size_t iterations{200'000};
    std::size_t rounds{7};
    bool csv{false};
};

bool parse_size(std::string_view text, std::size_t& value) {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

bool parse_options(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument{argv[i]};
        if (argument == "--help") {
            std::cout << "Usage: mo2_native_benchmarks [--iterations N] [--rounds N] [--csv]\n"
                         "Defaults: --iterations 200000 --rounds 7\n";
            return false;
        }
        if (argument == "--csv") {
            options.csv = true;
            continue;
        }
        if (argument == "--iterations" || argument == "--rounds") {
            if (++i >= argc) {
                std::cerr << "Missing value for " << argument << '\n';
                return false;
            }
            std::size_t value = 0;
            if (!parse_size(argv[i], value) || value == 0) {
                std::cerr << "Invalid positive integer for " << argument << '\n';
                return false;
            }
            if (argument == "--iterations") {
                if (value > 100'000'000) {
                    std::cerr << "--iterations must not exceed 100000000\n";
                    return false;
                }
                options.iterations = value;
            } else {
                if (value > 100) {
                    std::cerr << "--rounds must not exceed 100\n";
                    return false;
                }
                options.rounds = value;
            }
            continue;
        }
        std::cerr << "Unknown argument: " << argument << '\n';
        return false;
    }
    return true;
}

template <typename Work>
bool measure(const char* name, const Options& options, Work&& work) {
    (void)work(); // Warm-up: keep one-time initialization out of measured rounds.
    std::vector<double> samples;
    samples.reserve(options.rounds);
    std::uint64_t expected_checksum = 0;
    for (std::size_t round = 0; round < options.rounds; ++round) {
        const auto start = Clock::now();
        const std::uint64_t checksum = work();
        const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
        if (round == 0) expected_checksum = checksum;
        else if (checksum != expected_checksum) {
            std::cerr << "Unstable checksum in benchmark: " << name << '\n';
            return false;
        }
        samples.push_back(elapsed);
    }
    std::sort(samples.begin(), samples.end());
    const double minimum = samples.front();
    const double median = samples[samples.size() / 2];
    const double maximum = samples.back();
    const double operations_per_second = median > 0.0
        ? static_cast<double>(options.iterations) * 1'000'000.0 / median : 0.0;

    if (options.csv) {
        std::cout << name << ',' << options.iterations << ',' << options.rounds << ','
                  << minimum << ',' << median << ',' << maximum << ','
                  << operations_per_second << ',' << expected_checksum << '\n';
    } else {
        std::cout << name << ": " << options.iterations << " operations, "
                  << options.rounds << " measured rounds, min/median/max="
                  << minimum << '/' << median << '/' << maximum << " us, "
                  << operations_per_second << " ops/s, checksum="
                  << expected_checksum << '\n';
    }
    return true;
}
}

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) return 2;

    if (options.csv)
        std::cout << "benchmark,iterations,rounds,min_us,median_us,max_us,ops_per_second,checksum\n";
    else
        std::cout << "Mo2-3D native benchmarks (steady_clock; one warm-up, median of measured rounds)\n";

    if (!measure("MemoryArena allocate/reset", options, [&options] {
        mo2::MemoryArena arena(64);
        std::uint64_t checksum = 0;
        for (std::size_t i = 0; i < options.iterations; ++i) {
            if (i != 0) arena.reset();
            auto* memory = static_cast<std::uint32_t*>(
                arena.allocate(sizeof(std::uint32_t), alignof(std::uint32_t)));
            if (!memory) return std::uint64_t{0};
            *memory = static_cast<std::uint32_t>(i);
            checksum += *memory;
        }
        return checksum;
    })) return 1;

    struct CounterComponent { std::uint64_t value{0}; };
    if (!measure("ECS create/component/destroy", options, [&options] {
        mo2::EcsWorld world;
        std::uint64_t checksum = 0;
        for (std::size_t i = 0; i < options.iterations; ++i) {
            const auto entity = world.create();
            world.emplace<CounterComponent>(entity, CounterComponent{static_cast<std::uint64_t>(i)});
            checksum += world.get<CounterComponent>(entity)->value;
            world.destroy(entity);
        }
        return checksum;
    })) return 1;

    struct TickEvent { std::uint64_t value; };
    if (!measure("EventBus publish", options, [&options] {
        mo2::EventBus bus;
        std::uint64_t checksum = 0;
        bus.subscribe<TickEvent>([&checksum](const TickEvent& event) { checksum += event.value; });
        for (std::size_t i = 0; i < options.iterations; ++i)
            bus.publish(TickEvent{static_cast<std::uint64_t>(i)});
        return checksum;
    })) return 1;

    if (!options.csv)
        std::cout << "Informational only: compare results on the same machine, build type and toolchain.\n";
    return 0;
}
