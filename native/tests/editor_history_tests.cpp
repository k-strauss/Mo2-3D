#include "mo2/editor/editor_document.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

using namespace mo2::editor;

int main() {
    const auto root = std::filesystem::temp_directory_path() / "mo2_editor_document_tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root);
    const auto path = root / "main.mo2";
    { std::ofstream file(path); file << "abc"; }

    EditorWorkspace workspace;
    assert(workspace.open_file(path));
    auto* document = workspace.active_document();
    assert(document && !document->modified() && document->text() == "abc");
    document->set_cursor(3);
    assert(document->insert_text("d"));
    assert(document->text() == "abcd" && document->modified());
    assert(document->erase_text(0, 1));
    assert(document->text() == "bcd");
    assert(document->save());
    assert(!document->modified());
    assert(workspace.close_document(0));
    assert(workspace.document_count() == 0);
    std::filesystem::remove_all(root, ec);
    return 0;
}
