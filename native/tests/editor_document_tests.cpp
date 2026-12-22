#include "mo2/editor/editor_document.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace mo2::editor;

int main() {
    const auto root = std::filesystem::temp_directory_path() / "mo2_phase71_editor_tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root);

    const auto source_path = root / "main.mo2";
    {
        std::ofstream file(source_path, std::ios::binary);
        file << "score << 1;\nshow($score);";
    }

    EditorWorkspace workspace;
    assert(workspace.document_count() == 0);
    assert(workspace.open_file(source_path));
    assert(workspace.document_count() == 1);
    auto* active = workspace.active_document();
    assert(active != nullptr && !active->modified());
    assert(active->text() == "score << 1;\nshow($score);");
    assert(active->cursor_position().line == 1);

    active->set_cursor(12);
    assert(active->insert_text(" // note"));
    assert(active->modified());
    const auto position = active->cursor_position();
    assert(position.line == 2);
    assert(!workspace.close_document(0));
    assert(active->save());
    assert(!active->modified());

    assert(workspace.open_file(source_path));
    assert(workspace.document_count() == 1); // same path is not opened twice
    auto& second = workspace.new_document();
    second.set_text("new game;");
    assert(workspace.document_count() == 2);
    assert(workspace.active_index() == 1);
    assert(second.save_as(root / "new.mo2"));
    assert(workspace.close_document(1));
    assert(workspace.document_count() == 1);
    assert(workspace.close_document(0));
    assert(workspace.active_document() == nullptr);

    std::filesystem::remove_all(root, ec);
    std::cout << "Mo2-3D native editor document tests passed\n";
}
