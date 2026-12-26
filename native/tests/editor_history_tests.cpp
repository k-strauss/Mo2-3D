#include "mo2/editor/editor_document.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
using namespace mo2::editor;
int main(){
 auto root=std::filesystem::temp_directory_path()/"mo2_phase80_history";std::error_code ec;
 std::filesystem::remove_all(root,ec);std::filesystem::create_directories(root);auto path=root/"main.mo2";
 {std::ofstream f(path);f<<"abc";}
 EditorWorkspace w;assert(w.open_file(path));auto* d=w.active_document();assert(d&&!d->modified());
 d->set_cursor(3);assert(d->insert_text("d"));assert(d->undo());assert(d->text()=="abc"&&!d->modified());
 assert(d->redo()&&d->text()=="abcd"&&d->modified());assert(d->undo());assert(d->save());
 d->set_cursor(0);assert(d->insert_text("X"));assert(d->undo());assert(d->redo());assert(d->text()=="Xabc");
 assert(d->erase_text(0,1));assert(d->undo());assert(d->text()=="Xabc");assert(d->redo());
 assert(d->set_history_limit(2));assert(d->history_limit()==2);assert(!d->set_history_limit(0));
 d->set_text("replacement");assert(d->undo());assert(d->redo());assert(d->text()=="replacement");
 EditorExtensionRegistry ext;assert(ext.register_command("append",[](EditorDocument& doc,std::string&){doc.set_cursor(doc.text().size());return doc.insert_text(";");}));
 assert(ext.contains("append"));assert(!ext.register_command("append",{}));std::string error;
 assert(ext.execute("append",*d,error));assert(d->text()=="replacement;");assert(ext.unregister_command("append"));
 assert(!ext.execute("append",*d,error));assert(d->save());assert(!d->modified());
 assert(w.close_document(0));std::filesystem::remove_all(root,ec);return 0;
}