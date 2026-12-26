#include "mo2/resources/resource_streaming.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace mo2::resources {

ResourceStreamingManager::ResourceStreamingManager(ReadChunk reader, StreamingLimits limits)
    : reader_(std::move(reader)), limits_(limits) {
    if (limits_.chunk_size == 0) limits_.chunk_size = 1;
    if (limits_.max_resource_bytes == 0) limits_.max_resource_bytes = 1;
    if (limits_.max_resident_bytes == 0) limits_.max_resident_bytes = 1;
    if (limits_.max_requests == 0) limits_.max_requests = 1;
}

bool ResourceStreamingManager::valid_resource_path(std::string_view path) noexcept {
    if (path.empty() || path.size() > 1024 || path.front() == '/' ||
        path.front() == '\\' || path.find(':') != std::string_view::npos ||
        path.find('\\') != std::string_view::npos) return false;
    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == std::string_view::npos
            ? path.size() - start : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return true;
}

ResourceId ResourceStreamingManager::request(std::string path, int priority) {
    if (!reader_ || !valid_resource_path(path) || resources_.size() >= limits_.max_requests ||
        next_id_ == 0 || next_id_ == std::numeric_limits<ResourceId>::max()) return 0;
    const auto existing = by_path_.find(path);
    if (existing != by_path_.end()) {
        const auto* current = find(existing->second);
        if (current && current->state != StreamState::Cancelled &&
            current->state != StreamState::Failed) return existing->second;
        return 0;
    }
    StreamedResource resource;
    resource.id = next_id_++;
    resource.path = std::move(path);
    resource.priority = priority;
    resource.revision = 1;
    const auto id = resource.id;
    by_path_.emplace(resource.path, id);
    resources_.push_back(std::move(resource));
    return id;
}

const StreamedResource* ResourceStreamingManager::find(ResourceId id) const noexcept {
    const auto it = std::find_if(resources_.begin(), resources_.end(),
        [id](const StreamedResource& r) { return r.id == id; });
    return it == resources_.end() ? nullptr : &*it;
}
const StreamedResource* ResourceStreamingManager::find(std::string_view path) const noexcept {
    const auto it = by_path_.find(std::string(path));
    return it == by_path_.end() ? nullptr : find(it->second);
}

bool ResourceStreamingManager::can_reserve(std::size_t additional) const noexcept {
    return additional <= limits_.max_resident_bytes &&
           resident_bytes_ <= limits_.max_resident_bytes - additional;
}

void ResourceStreamingManager::fail(StreamedResource& resource, std::string message) {
    resident_bytes_ -= resource.bytes.size();
    resource.bytes.clear();
    resource.state = StreamState::Failed;
    resource.error = std::move(message);
    ++resource.revision;
}

std::size_t ResourceStreamingManager::pump(std::size_t byte_budget) {
    if (byte_budget == 0 || !reader_) return 0;
    std::vector<StreamedResource*> pending;
    for (auto& resource : resources_)
        if (resource.state == StreamState::Queued || resource.state == StreamState::Streaming)
            pending.push_back(&resource);
    std::stable_sort(pending.begin(), pending.end(), [](const auto* a, const auto* b) {
        return a->priority > b->priority;
    });

    std::size_t consumed = 0;
    while (consumed < byte_budget) {
        bool progressed = false;
        for (auto* resource : pending) {
            if (consumed >= byte_budget) break;
            if (resource->state != StreamState::Queued &&
                resource->state != StreamState::Streaming) continue;
            const auto remaining = byte_budget - consumed;
            const auto allowance = std::min(limits_.chunk_size, remaining);
            if (resource->bytes.size() >= limits_.max_resource_bytes) {
                fail(*resource, "Resource exceeds configured size limit or did not signal completion.");
                continue;
            }
            const auto capacity = limits_.max_resource_bytes - resource->bytes.size();
            const auto read_limit = std::min(allowance, capacity);
            if (read_limit == 0) {
                fail(*resource, "Resource exceeds configured size limit.");
                continue;
            }
            StreamReadResult result;
            try {
                result = reader_(resource->path, resource->bytes.size(), read_limit);
            } catch (...) {
                fail(*resource, "Resource reader threw an exception.");
                continue;
            }
            if (!result.error.empty()) {
                fail(*resource, std::move(result.error));
                continue;
            }
            if (result.bytes.size() > read_limit) {
                fail(*resource, "Resource reader returned more bytes than requested.");
                continue;
            }
            if (result.bytes.empty() && !result.complete) {
                fail(*resource, "Resource reader made no progress.");
                continue;
            }
            if (!can_reserve(result.bytes.size())) {
                fail(*resource, "Resident resource memory budget exceeded.");
                continue;
            }
            const auto count = result.bytes.size();
            resource->bytes.insert(resource->bytes.end(), result.bytes.begin(), result.bytes.end());
            resident_bytes_ += count;
            consumed += count;
            resource->state = result.complete ? StreamState::Ready : StreamState::Streaming;
            resource->error.clear();
            ++resource->revision;
            progressed = progressed || count != 0 || result.complete;
        }
        if (!progressed) break;
    }
    return consumed;
}

bool ResourceStreamingManager::cancel(ResourceId id) {
    auto it = std::find_if(resources_.begin(), resources_.end(),
        [id](const StreamedResource& r) { return r.id == id; });
    if (it == resources_.end() || it->state == StreamState::Ready ||
        it->state == StreamState::Failed || it->state == StreamState::Cancelled) return false;
    resident_bytes_ -= it->bytes.size();
    it->bytes.clear();
    it->state = StreamState::Cancelled;
    ++it->revision;
    return true;
}

bool ResourceStreamingManager::release(ResourceId id) {
    const auto it = std::find_if(resources_.begin(), resources_.end(),
        [id](const StreamedResource& r) { return r.id == id; });
    if (it == resources_.end()) return false;
    resident_bytes_ -= it->bytes.size();
    by_path_.erase(it->path);
    resources_.erase(it);
    return true;
}
std::size_t ResourceStreamingManager::resident_bytes() const noexcept { return resident_bytes_; }
std::size_t ResourceStreamingManager::request_count() const noexcept { return resources_.size(); }
const StreamingLimits& ResourceStreamingManager::limits() const noexcept { return limits_; }

} // namespace mo2::resources
