#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace mo2::resources {

using ResourceId = std::uint64_t;

enum class StreamState : std::uint8_t { Queued, Streaming, Ready, Failed, Cancelled };

struct StreamReadResult {
    std::vector<std::uint8_t> bytes;
    bool complete{false};
    std::string error;
};

using ReadChunk = std::function<StreamReadResult(
    std::string_view path, std::uint64_t offset, std::size_t max_bytes)>;

struct StreamingLimits {
    std::size_t chunk_size{64U * 1024U};
    std::size_t max_resource_bytes{256U * 1024U * 1024U};
    std::size_t max_resident_bytes{512U * 1024U * 1024U};
    std::size_t max_requests{4096};
};

struct StreamedResource {
    ResourceId id{0};
    std::string path;
    StreamState state{StreamState::Queued};
    int priority{0};
    std::vector<std::uint8_t> bytes;
    std::string error;
    std::uint64_t revision{0};
};

class ResourceStreamingManager {
public:
    explicit ResourceStreamingManager(ReadChunk reader, StreamingLimits limits = {});

    ResourceId request(std::string path, int priority = 0);
    bool cancel(ResourceId id);
    bool release(ResourceId id);
    const StreamedResource* find(ResourceId id) const noexcept;
    const StreamedResource* find(std::string_view path) const noexcept;

    // Reads at most byte_budget bytes per call, in priority/FIFO order.
    std::size_t pump(std::size_t byte_budget);
    std::size_t resident_bytes() const noexcept;
    std::size_t request_count() const noexcept;
    const StreamingLimits& limits() const noexcept;

    static bool valid_resource_path(std::string_view path) noexcept;

private:
    void fail(StreamedResource& resource, std::string message);
    bool can_reserve(std::size_t additional) const noexcept;

    ReadChunk reader_;
    StreamingLimits limits_;
    ResourceId next_id_{1};
    std::size_t resident_bytes_{0};
    std::vector<StreamedResource> resources_;
    std::unordered_map<std::string, ResourceId> by_path_;
};

} // namespace mo2::resources
