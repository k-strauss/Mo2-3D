#include "mo2/assets/asset_catalog.hpp"
#include "mo2/assets/resource_manager.hpp"
#include "mo2/core/runtime.hpp"
#include "mo2/scripting/script_runtime.hpp"

#include <cassert>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

int main() {
    // Exercise several native subsystems together through one application flow.
    mo2::EngineRuntime engine;
    assert(!engine.running());
    assert(engine.start());
    const auto entity = engine.scene().create_entity("Integration entity");
    assert(entity != 0 && engine.scene().find_entity(entity));

    const auto first_frame = engine.update(0.016F);
    assert(first_frame.advanced);
    assert(first_frame.frame_index == 1);
    assert(std::fabs(first_frame.applied_delta - 0.016F) < 0.0001F);
    const auto invalid_frame = engine.update(-1.0F);
    assert(!invalid_frame.advanced);
    assert(engine.frame_count() == 1);

    mo2::assets::AssetCatalog catalog;
    const auto texture = catalog.register_asset("textures/test.png", "texture");
    const auto material = catalog.register_asset("materials/test.mat", "material");
    const auto model = catalog.register_asset("models/test.obj", "model");
    assert(texture && material && model);
    assert(catalog.set_dependencies(material, {texture}));
    assert(catalog.set_dependencies(model, {material}));
    assert((catalog.import_order(model) ==
            std::vector<mo2::assets::AssetId>{texture, material, model}));

    // The catalog metadata drives a typed runtime resource cache.
    mo2::ResourceManager resources;
    auto loaded_model = resources.load<std::string>(
        "models/test.obj", [] { return std::string("runtime-model-data"); });
    assert(loaded_model && *loaded_model == "runtime-model-data");
    auto cached_model = resources.load<std::string>(
        "models/test.obj", [] { return std::string("should-not-run"); });
    assert(cached_model == loaded_model);
    assert(resources.stats().hits == 1);
    assert(resources.unload<std::string>("models/test.obj"));
    assert(resources.size() == 0);

    // Register a native script function and invoke it against the scene state.
    mo2::scripting::ScriptRuntime scripts;
    std::string error;
    assert(scripts.register_function(
        "integration", "entity_count", 0, 0,
        [](const std::vector<mo2::scripting::ScriptValue>&,
           mo2::scripting::ScriptExecutionContext&) -> mo2::scripting::ScriptValue {
            return 1.0;
        }, error));
    mo2::scripting::ScriptValue script_result;
    assert(scripts.call("entity_count", {}, script_result, error));
    assert(std::get<double>(script_result) == 1.0);

    engine.stop();
    assert(!engine.running());
    assert(!engine.update(0.016F).advanced);
    return 0;
}
