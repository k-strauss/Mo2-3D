#include "mo2/resources/resource_streaming.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

using namespace mo2::resources;

int main() {
    const std::vector<std::uint8_t> low_data{1, 2, 3, 4, 5, 6};
    const std::vector<std::uint8_t> high_data{9, 8, 7, 6};
    StreamingLimits limits;
    limits.chunk_size = 2;
    limits.max_resource_bytes = 16;
    limits.max_resident_bytes = 32;
    limits.max_requests = 8;

    ResourceStreamingManager manager([&](std::string_view path, std::uint64_t offset,
                                          std::size_t maximum) {
        const auto& data = path == "textures/high.bin" ? high_data : low_data;
        StreamReadResult result;
        const auto begin = static_cast<std::size_t>(offset);
        const auto count = std::min(maximum, data.size() - std::min(begin, data.size()));
        result.bytes.insert(result.bytes.end(), data.begin() + static_cast<std::ptrdiff_t>(begin),
                            data.begin() + static_cast<std::ptrdiff_t>(begin + count));
        result.complete = begin + count >= data.size();
        return result;
    }, limits);

    assert(ResourceStreamingManager::valid_resource_path("models/ship.mesh"));
    assert(!ResourceStreamingManager::valid_resource_path("../secret"));
    assert(!ResourceStreamingManager::valid_resource_path("/absolute/file"));
    assert(!ResourceStreamingManager::valid_resource_path("folder//file"));
    assert(!ResourceStreamingManager::valid_resource_path("C:/file"));

    const auto low = manager.request("textures/low.bin", 1);
    const auto high = manager.request("textures/high.bin", 10);
    assert(low && high && manager.request("textures/high.bin", 0) == high);
    assert(manager.pump(2) == 2);
    assert(manager.find(high)->bytes[0] == 9);
    assert(manager.find(high)->state == StreamState::Streaming);
    assert(manager.pump(8) == 8);
    assert(manager.find(high)->state == StreamState::Ready);
    assert(manager.find(low)->state == StreamState::Ready);
    assert(manager.find(high)->bytes == high_data);
    assert(manager.find(low)->bytes == low_data);
    assert(manager.resident_bytes() == 10);

    assert(manager.release(high));
    assert(manager.resident_bytes() == 6);
    assert(manager.cancel(low) == false);
    assert(manager.release(low));
    assert(manager.resident_bytes() == 0);

    StreamingLimits tight = limits;
    tight.max_resident_bytes = 2;
    ResourceStreamingManager bounded([&](std::string_view, std::uint64_t, std::size_t max) {
        StreamReadResult r;
        r.bytes.assign(max, 42);
        r.complete = false;
        return r;
    }, tight);
    const auto bounded_id = bounded.request("cache/large.bin");
    assert(bounded_id);
    assert(bounded.pump(2) == 2);
    assert(bounded.pump(2) == 0);
    assert(bounded.find(bounded_id)->state == StreamState::Failed);
    assert(bounded.resident_bytes() == 0);

    ResourceStreamingManager no_progress([](std::string_view, std::uint64_t, std::size_t) {
        return StreamReadResult{};
    });
    const auto stuck = no_progress.request("cache/stuck.bin");
    assert(stuck && no_progress.pump(16) == 0);
    assert(no_progress.find(stuck)->state == StreamState::Failed);
    return 0;
}
