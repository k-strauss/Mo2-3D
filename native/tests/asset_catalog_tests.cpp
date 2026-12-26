#include "mo2/assets/asset_catalog.hpp"

#include <cassert>
#include <string>
#include <vector>

using namespace mo2::assets;

int main() {
    AssetCatalog catalog;
    const auto texture = catalog.register_asset("textures/stone.png", "texture");
    const auto material = catalog.register_asset("materials/stone.mat", "material");
    const auto model = catalog.register_asset("models/stone.obj", "model");
    assert(texture && material && model);
    assert(catalog.size() == 3);

    assert(catalog.register_asset("textures/stone.png", "texture") == texture);
    assert(catalog.register_asset("textures/stone.png", "audio") == 0);
    assert(catalog.find("models/stone.obj")->id == model);
    assert(catalog.find(999999) == nullptr);

    assert(catalog.set_dependencies(material, {texture, texture}));
    assert(catalog.find(material)->dependencies.size() == 1);
    assert(catalog.set_dependencies(model, {material}));
    assert(!catalog.set_dependencies(texture, {model})); // cycle
    assert(!catalog.set_dependencies(model, {123456789}));
    assert(!catalog.set_dependencies(model, {model}));

    const auto order = catalog.import_order(model);
    assert((order == std::vector<AssetId>{texture, material, model}));
    assert(catalog.import_order(0).empty());

    assert(!catalog.unregister_asset(texture)); // still referenced
    assert(catalog.unregister_asset(model));
    assert(catalog.unregister_asset(material));
    assert(catalog.unregister_asset(texture));
    assert(catalog.size() == 0);

    assert(!AssetCatalog::valid_source_path("../outside"));
    assert(!AssetCatalog::valid_source_path("/absolute/file"));
    assert(!AssetCatalog::valid_source_path("C:/asset"));
    assert(!AssetCatalog::valid_source_path("folder//asset"));
    assert(AssetCatalog::valid_source_path("models/ship.obj"));
    assert(AssetCatalog::stable_id("a") == AssetCatalog::stable_id("a"));

    AssetCatalogLimits limits;
    limits.max_assets = 1;
    limits.max_dependencies = 1;
    AssetCatalog bounded(limits);
    assert(bounded.register_asset("a.bin", "binary"));
    assert(bounded.register_asset("b.bin", "binary") == 0);
    return 0;
}
