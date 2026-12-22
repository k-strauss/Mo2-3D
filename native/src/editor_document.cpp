#include "mo2/editor/editor_document.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>

namespace mo2::editor {

EditorDocument::EditorDocument(std::filesystem::path path) : path_(std::move(path)) {}

const std::filesystem::path& EditorDocument::path() const noexcept { return path_; }
const std::string& EditorDocument::text() const noexcept { return text_; }
bool EditorDocument::modified() const noexcept { return modified_; }
std::size_t EditorDocument::cursor() const noexcept { return cursor_; }

TextPosition EditorDocument::cursor_position() const noexcept {
    TextPosition position;
    const auto end = std::min(cursor_, text_.size());
    for (std::size_t i = 0; i < end; ++i) {
        if (text_[i] == '\n') {
            ++position.line;
            position.column = 1;
        } else {
            ++position.column;
        }
    }
    return position;
}

void EditorDocument::set_cursor(std::size_t offset) noexcept {
    cursor_ = std::min(offset, text_.size());
}

void EditorDocument::set_text(std::string text) {
    text_ = std::move(text);
    cursor_ = std::min(cursor_, text_.size());
    modified_ = true;
}

bool EditorDocument::insert_text(std::string_view text) {
    if (text.empty()) return true;
    text_.insert(cursor_, text);
    cursor_ += text.size();
    modified_ = true;
    return true;
}

bool EditorDocument::erase_text(std::size_t offset, std::size_t length) {
    if (offset > text_.size() || length > text_.size() - offset) return false;
    if (length == 0) return true;
    text_.erase(offset, length);
    if (cursor_ > offset) cursor_ = cursor_ >= offset + length ? cursor_ - length : offset;
    modified_ = true;
    return true;
}

bool EditorDocument::load(std::string* error) {
    if (path_.empty()) {
        if (error) *error = "document has no file path";
        return false;
    }
    std::ifstream file(path_, std::ios::binary);
    if (!file) {
        if (error) *error = "cannot open document for reading: " + path_.string();
        return false;
    }
    std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (file.bad()) {
        if (error) *error = "failed while reading document: " + path_.string();
        return false;
    }
    text_ = std::move(contents);
    cursor_ = 0;
    modified_ = false;
    return true;
}

bool EditorDocument::save(std::string* error) {
    if (path_.empty()) {
        if (error) *error = "document has no file path; use save_as";
        return false;
    }
    std::error_code ec;
    if (!path_.parent_path().empty())
        std::filesystem::create_directories(path_.parent_path(), ec);
    if (ec) {
        if (error) *error = "cannot create document directory: " + ec.message();
        return false;
    }
    std::ofstream file(path_, std::ios::binary | std::ios::trunc);
    if (!file) {
        if (error) *error = "cannot open document for writing: " + path_.string();
        return false;
    }
    file.write(text_.data(), static_cast<std::streamsize>(text_.size()));
    if (!file) {
        if (error) *error = "failed while writing document: " + path_.string();
        return false;
    }
    modified_ = false;
    return true;
}

bool EditorDocument::save_as(std::filesystem::path path, std::string* error) {
    if (path.empty()) {
        if (error) *error = "save path must not be empty";
        return false;
    }
    auto previous = std::move(path_);
    path_ = std::move(path);
    if (!save(error)) {
        path_ = std::move(previous);
        return false;
    }
    return true;
}

EditorDocument& EditorWorkspace::new_document() {
    documents_.emplace_back();
    active_index_ = documents_.size() - 1;
    return documents_.back();
}

bool EditorWorkspace::open_file(const std::filesystem::path& path, std::string* error) {
    if (path.empty()) {
        if (error) *error = "file path must not be empty";
        return false;
    }
    std::error_code ec;
    const auto normalized = std::filesystem::absolute(path, ec).lexically_normal();
    if (ec) {
        if (error) *error = "cannot normalize file path: " + ec.message();
        return false;
    }
    for (std::size_t i = 0; i < documents_.size(); ++i) {
        const auto& existing = documents_[i].path();
        if (!existing.empty() && std::filesystem::absolute(existing, ec).lexically_normal() == normalized) {
            active_index_ = i;
            return true;
        }
        ec.clear();
    }
    EditorDocument candidate(normalized);
    if (!candidate.load(error)) return false;
    documents_.push_back(std::move(candidate));
    active_index_ = documents_.size() - 1;
    return true;
}

bool EditorWorkspace::close_document(std::size_t index, bool discard_changes) {
    if (index >= documents_.size()) return false;
    if (documents_[index].modified() && !discard_changes) return false;
    documents_.erase(documents_.begin() + static_cast<std::ptrdiff_t>(index));
    if (documents_.empty()) {
        active_index_ = no_active_document;
    } else if (active_index_ == index) {
        active_index_ = std::min(index, documents_.size() - 1);
    } else if (active_index_ > index) {
        --active_index_;
    }
    return true;
}

bool EditorWorkspace::activate(std::size_t index) noexcept {
    if (index >= documents_.size()) return false;
    active_index_ = index;
    return true;
}
std::size_t EditorWorkspace::document_count() const noexcept { return documents_.size(); }
std::size_t EditorWorkspace::active_index() const noexcept { return active_index_; }
EditorDocument* EditorWorkspace::active_document() noexcept {
    return active_index_ < documents_.size() ? &documents_[active_index_] : nullptr;
}
const EditorDocument* EditorWorkspace::active_document() const noexcept {
    return active_index_ < documents_.size() ? &documents_[active_index_] : nullptr;
}
EditorDocument* EditorWorkspace::document(std::size_t index) noexcept {
    return index < documents_.size() ? &documents_[index] : nullptr;
}
const EditorDocument* EditorWorkspace::document(std::size_t index) const noexcept {
    return index < documents_.size() ? &documents_[index] : nullptr;
}

} // namespace mo2::editor
