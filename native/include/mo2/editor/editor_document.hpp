#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mo2::editor {

struct TextPosition {
    std::size_t line{1};
    std::size_t column{1};
};

class EditorDocument {
public:
    explicit EditorDocument(std::filesystem::path path = {});

    const std::filesystem::path& path() const noexcept;
    const std::string& text() const noexcept;
    bool modified() const noexcept;
    std::size_t cursor() const noexcept;
    TextPosition cursor_position() const noexcept;

    void set_cursor(std::size_t offset) noexcept;
    void set_text(std::string text);
    bool insert_text(std::string_view text);
    bool erase_text(std::size_t offset, std::size_t length);
    bool load(std::string* error = nullptr);
    bool save(std::string* error = nullptr);
    bool save_as(std::filesystem::path path, std::string* error = nullptr);

private:
    std::filesystem::path path_;
    std::string text_;
    std::size_t cursor_{0};
    bool modified_{false};
};

class EditorWorkspace {
public:
    EditorDocument& new_document();
    bool open_file(const std::filesystem::path& path, std::string* error = nullptr);
    bool close_document(std::size_t index, bool discard_changes = false);
    bool activate(std::size_t index) noexcept;

    std::size_t document_count() const noexcept;
    std::size_t active_index() const noexcept;
    EditorDocument* active_document() noexcept;
    const EditorDocument* active_document() const noexcept;
    EditorDocument* document(std::size_t index) noexcept;
    const EditorDocument* document(std::size_t index) const noexcept;

private:
    static constexpr std::size_t no_active_document = static_cast<std::size_t>(-1);
    std::vector<EditorDocument> documents_;
    std::size_t active_index_{no_active_document};
};

} // namespace mo2::editor
