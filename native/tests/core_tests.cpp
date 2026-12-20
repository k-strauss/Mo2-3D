#include "mo2/assets/model_importer.hpp"
#include "mo2/core/camera.hpp"
#include "mo2/core/build_info.hpp"
#include "mo2/core/event_bus.hpp"
#include "mo2/core/result.hpp"
#include "mo2/core/logger.hpp"
#include "mo2/core/config_store.hpp"
#include "mo2/core/task_system.hpp"
#include "mo2/core/memory_arena.hpp"
#include "mo2/core/object_pool.hpp"
#include "mo2/core/runtime.hpp"
#include "mo2/assets/resource_manager.hpp"
#include "mo2/ecs/ecs_world.hpp"
#include "mo2/core/scene.hpp"
#include "mo2/render/opengl_renderer.hpp"
#include "mo2/render/render_backend.hpp"
#include "mo2/render/vulkan_device.hpp"
#include "mo2/render/directx12_device.hpp"
#include "mo2/render/metal_device.hpp"
#include "mo2/render/pbr_pipeline.hpp"
#include "mo2/render/lighting.hpp"
#include "mo2/world/terrain.hpp"
#include "mo2/render/effects.hpp"
#include "mo2/physics/physics_world.hpp"
#include "mo2/animation/skeletal_animation.hpp"
#include "mo2/ai/navigation.hpp"
#include "mo2/audio/audio_engine.hpp"
#include "mo2/plugins/plugin_manager.hpp"

#include <cassert>
#include <atomic>
#include <future>
#include <stdexcept>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace {

class TestAudioBackend final : public mo2::audio::AudioBackend {
public:
    mo2::audio::VoiceId play(const mo2::audio::AudioSource&, const mo2::audio::VoiceParameters& p) override { last=p; ++plays; return next++; }
    void stop(mo2::audio::VoiceId) noexcept override { ++stops; }
    void pause(mo2::audio::VoiceId, bool) noexcept override { ++pauses; }
    void update(mo2::audio::VoiceId, const mo2::audio::VoiceParameters& p) noexcept override { last=p; ++updates; }
    mo2::audio::VoiceId next{1}; int plays{0},stops{0},pauses{0},updates{0}; mo2::audio::VoiceParameters last{};
};

class TestRenderBackend final : public mo2::RenderBackend {
public:
    mo2::RenderBackendType backend_type() const noexcept override { return mo2::RenderBackendType::Custom; }
    mo2::RenderCapabilities capabilities() const noexcept override { return {}; }
    bool initialized() const noexcept override { return active; }
    void begin_frame(int, int, const std::array<float, 4>&) override { ++frames; }
    bool create_mesh(const mo2::MeshData&, mo2::RenderMeshHandle& handle, std::string*) override {
        handle.value = next++;
        ++mesh_creates;
        return active;
    }
    bool create_texture(const mo2::TextureData&, mo2::RenderTextureHandle& handle, std::string*) override {
        handle.value = next++;
        ++texture_creates;
        return active;
    }
    bool draw_mesh(mo2::RenderMeshHandle mesh, const std::array<float, 16>&,
                   const mo2::PbrMaterial&, const mo2::LightingEnvironment&,
                   mo2::RenderTextureHandle, const mo2::ShadowMap*) override {
        ++draws;
        return active && static_cast<bool>(mesh);
    }
    void release_mesh(mo2::RenderMeshHandle& handle) noexcept override { handle = {}; ++mesh_releases; }
    void release_texture(mo2::RenderTextureHandle& handle) noexcept override { handle = {}; ++texture_releases; }
    void shutdown() noexcept override { active = false; }
    bool active{true};
    std::uint64_t next{1};
    int frames{0}, mesh_creates{0}, texture_creates{0}, draws{0}, mesh_releases{0}, texture_releases{0};
};

bool near(float a, float b, float epsilon=0.0001F) {
    return std::fabs(a-b) <= epsilon;
}
}

int main(int argc, char** argv) {
    // Phase 47: heightfield sampling, mesh generation, deterministic foliage and environment validation.
    mo2::TerrainData terrain;
    terrain.width = 3;
    terrain.depth = 3;
    terrain.cell_size = 2.0F;
    terrain.heights = {0.0F, 1.0F, 2.0F,
                       1.0F, 2.0F, 3.0F,
                       2.0F, 3.0F, 4.0F};
    assert(mo2::is_valid_terrain(terrain));
    float sampled_height = -1.0F;
    assert(mo2::sample_terrain_height(terrain, 1.0F, 1.0F, sampled_height));
    assert(near(sampled_height, 1.0F));
    assert(mo2::sample_terrain_height(terrain, 4.0F, 4.0F, sampled_height));
    assert(near(sampled_height, 4.0F));
    assert(!mo2::sample_terrain_height(terrain, 5.0F, 1.0F, sampled_height));
    const auto terrain_mesh = mo2::generate_terrain_mesh(terrain);
    assert(terrain_mesh.vertices.size() == 9);
    assert(terrain_mesh.indices.size() == 24);
    assert(near(terrain_mesh.vertices.front().normal[1], 1.0F / std::sqrt(1.5F), 0.001F));
    auto invalid_terrain = terrain;
    invalid_terrain.heights.pop_back();
    assert(!mo2::is_valid_terrain(invalid_terrain));
    bool invalid_terrain_rejected = false;
    try { (void)mo2::generate_terrain_mesh(invalid_terrain); }
    catch (const std::invalid_argument&) { invalid_terrain_rejected = true; }
    assert(invalid_terrain_rejected);

    mo2::VegetationSettings vegetation_settings;
    vegetation_settings.instances_per_square_meter = 0.5F;
    vegetation_settings.maximum_slope_degrees = 45.0F;
    vegetation_settings.seed = 42;
    const auto vegetation_a = mo2::generate_vegetation(terrain, vegetation_settings);
    const auto vegetation_b = mo2::generate_vegetation(terrain, vegetation_settings);
    assert(!vegetation_a.empty() && vegetation_a.size() == vegetation_b.size());
    for (std::size_t i = 0; i < vegetation_a.size(); ++i) {
        assert(vegetation_a[i].position == vegetation_b[i].position);
        assert(near(vegetation_a[i].yaw_radians, vegetation_b[i].yaw_radians));
        assert(near(vegetation_a[i].scale, vegetation_b[i].scale));
        assert(vegetation_a[i].position[1] >= 0.0F && vegetation_a[i].position[1] <= 4.0F);
    }
    vegetation_settings.maximum_slope_degrees = 91.0F;
    assert(!mo2::is_valid_vegetation_settings(vegetation_settings));
    vegetation_settings.maximum_slope_degrees = 45.0F;
    vegetation_settings.maximum_instances = 0;
    assert(mo2::generate_vegetation(terrain, vegetation_settings).empty());

    mo2::WaterSurfaceSettings water_settings;
    assert(mo2::is_valid_water_settings(water_settings));
    water_settings.opacity = 1.5F;
    assert(!mo2::is_valid_water_settings(water_settings));
    mo2::EnvironmentSettings environment_settings;
    assert(mo2::is_valid_environment_settings(environment_settings));
    environment_settings.fog_density = -0.1F;
    assert(!mo2::is_valid_environment_settings(environment_settings));

    // Phase 46: cascaded shadow split generation and point-light falloff.
    mo2::ShadowSettings shadow_settings;
    assert(mo2::is_valid_shadow_settings(shadow_settings));
    const auto cascades = mo2::make_shadow_cascades(shadow_settings);
    assert(cascades.split_depths.size() == 5);
    assert(near(cascades.split_depths.front(), shadow_settings.camera_near));
    assert(near(cascades.split_depths.back(), shadow_settings.camera_far));
    for (std::size_t i = 1; i < cascades.split_depths.size(); ++i) {
        assert(cascades.split_depths[i] > cascades.split_depths[i - 1]);
    }
    shadow_settings.cascade_count = 1;
    shadow_settings.split_lambda = 0.0F;
    assert(mo2::make_shadow_cascades(shadow_settings).split_depths.size() == 2);
    shadow_settings.map_resolution = 1000;
    assert(!mo2::is_valid_shadow_settings(shadow_settings));
    bool invalid_shadow_settings_rejected = false;
    try { (void)mo2::make_shadow_cascades(shadow_settings); }
    catch (const std::invalid_argument&) { invalid_shadow_settings_rejected = true; }
    assert(invalid_shadow_settings_rejected);
    assert(near(mo2::point_light_attenuation(2.0F, 10.0F), 0.2496F, 0.001F));
    assert(mo2::point_light_attenuation(10.0F, 10.0F) == 0.0F);
    assert(mo2::point_light_attenuation(-1.0F, 10.0F) == 0.0F);
    mo2::LightingEnvironment disabled_light_environment;
    mo2::DirectionalLight disabled_directional;
    disabled_directional.direction = {0.0F, 0.0F, 0.0F};
    disabled_directional.enabled = false;
    disabled_light_environment.directional_lights.push_back(disabled_directional);
    assert(mo2::is_valid_lighting(disabled_light_environment));

    // Phase 45: extended PBR controls and deterministic shader feature keys.
    mo2::PbrMaterial pbr_material;
    assert(mo2::is_valid_material(pbr_material));
    assert(pbr_material.alpha_mode == mo2::PbrAlphaMode::Opaque);
    auto pbr_features = mo2::make_pbr_shader_features(pbr_material);
    assert(mo2::pbr_shader_feature_mask(pbr_features) == 0U);
    pbr_material.alpha_mode = mo2::PbrAlphaMode::Mask;
    pbr_material.double_sided = true;
    pbr_material.unlit = true;
    mo2::PbrTextureBindings pbr_textures;
    pbr_textures.base_color = 11;
    pbr_textures.normal = 12;
    pbr_textures.occlusion = 13;
    pbr_textures.emissive = 14;
    pbr_features = mo2::make_pbr_shader_features(pbr_material, pbr_textures);
    assert(pbr_features.base_color_texture && pbr_features.normal_texture);
    assert(pbr_features.occlusion_texture && pbr_features.emissive_texture);
    assert(pbr_features.alpha_mask && pbr_features.double_sided && pbr_features.unlit);
    const auto pbr_mask = mo2::pbr_shader_feature_mask(pbr_features);
    assert((pbr_mask & (1U << 5U)) != 0U && (pbr_mask & (1U << 7U)) != 0U);
    pbr_material.alpha_mode = mo2::PbrAlphaMode::Blend;
    assert(mo2::make_pbr_shader_features(pbr_material).alpha_blend);
    pbr_material.normal_scale = -1.0F;
    assert(!mo2::is_valid_material(pbr_material));
    pbr_material.normal_scale = 1.0F;
    pbr_material.occlusion_strength = 1.1F;
    assert(!mo2::is_valid_material(pbr_material));
    pbr_material.occlusion_strength = 1.0F;
    pbr_material.alpha_mode = static_cast<mo2::PbrAlphaMode>(255);
    assert(!mo2::is_valid_material(pbr_material));

    // Phase 44: Metal bootstrap starts in a safe, portable state.
    mo2::MetalDevice metal_device;
    assert(!metal_device.initialized());
    assert(metal_device.device_name().empty());
    assert(metal_device.capabilities().max_texture_size == 0);
    if (!mo2::MetalDevice::sdk_available()) {
        std::string metal_error;
        assert(!metal_device.initialize(&metal_error));
        assert(!metal_error.empty());
        assert(!metal_device.initialized());
    }

    // Phase 43: Direct3D 12 bootstrap starts in a safe, portable state.
    mo2::DirectX12Device directx12_device;
    assert(!directx12_device.initialized());
    assert(directx12_device.device_name().empty());
    assert(directx12_device.feature_level() == 0);
    assert(directx12_device.capabilities().max_texture_size == 0);
    if (!mo2::DirectX12Device::sdk_available()) {
        std::string directx_error;
        assert(!directx12_device.initialize(&directx_error));
        assert(!directx_error.empty());
        assert(!directx12_device.initialized());
    }

    // Phase 42: Vulkan bootstrap has a safe, hardware-independent initial state.
    mo2::VulkanDevice vulkan_device;
    assert(!vulkan_device.initialized());
    assert(vulkan_device.device_name().empty());
    assert(vulkan_device.api_version() == 0);
    assert(vulkan_device.graphics_queue_family() == 0);
    assert(vulkan_device.capabilities().max_texture_size == 0);
    if (!mo2::VulkanDevice::sdk_available()) {
        std::string vulkan_error;
        assert(!vulkan_device.initialize(&vulkan_error));
        assert(!vulkan_error.empty());
        assert(!vulkan_device.initialized());
    }

    // Phase 31: the binary exposes consistent native architecture metadata.
    const auto& build = mo2::build_info();
    assert(build.native_architecture_version == "3.0.0-dev");
    assert(build.engine_version == "2.0.0-dev");
    assert(build.language_version == "1.0.4");
    assert(!build.compiler.empty());
    assert(!build.platform.empty());
    assert(build.cxx_standard >= 20);

    // Phase 32: the native runtime owns a scene and advances it safely.
    mo2::RuntimeSettings runtime_settings;
    runtime_settings.max_frame_delta = 0.1F;
    mo2::EngineRuntime runtime(runtime_settings);
    assert(!runtime.running());
    assert(!runtime.update(1.0F / 60.0F).advanced);
    assert(runtime.start());
    const auto runtime_entity = runtime.scene().create_entity("RuntimeBody");
    mo2::RigidBody runtime_body;
    assert(runtime.physics().add_body(runtime_entity, runtime_body));
    const auto invalid_runtime_frame = runtime.update(-1.0F);
    assert(!invalid_runtime_frame.advanced);
    const auto runtime_frame = runtime.update(0.5F);
    assert(runtime_frame.advanced);
    assert(near(runtime_frame.applied_delta, 0.1F));
    assert(runtime_frame.frame_index == 1);
    assert(runtime.frame_count() == 1);
    assert(runtime.last_delta_time() == runtime_frame.applied_delta);
    assert(runtime.scene().find_entity(runtime_entity)->transform.position.y < 0.0F);
    runtime.stop();
    assert(!runtime.running());
    assert(!runtime.update(1.0F / 60.0F).advanced);

    // Phase 33: bounded arena allocation and reusable fixed-capacity object slots.
    mo2::MemoryArena arena(128);
    assert(arena.capacity() == 128);
    void* arena_first = arena.allocate(12, 8);
    assert(arena_first != nullptr);
    assert(reinterpret_cast<std::uintptr_t>(arena_first) % 8 == 0);
    assert(arena.owns(arena_first));
    assert(arena.allocate(200) == nullptr);
    assert(arena.allocate(4, 3) == nullptr);
    const auto arena_used = arena.used();
    assert(arena_used >= 12 && arena.remaining() == arena.capacity() - arena_used);
    arena.reset();
    assert(arena.used() == 0 && arena.remaining() == arena.capacity());

    struct PoolProbe {
        explicit PoolProbe(int value_in) : value(value_in) {}
        int value;
    };
    mo2::ObjectPool<PoolProbe> pool(2);
    auto* pooled_a = pool.create(10);
    auto* pooled_b = pool.create(20);
    assert(pooled_a != nullptr && pooled_b != nullptr);
    assert(pool.create(30) == nullptr);
    assert(pool.active() == 2 && pool.available() == 0);
    assert(!pool.destroy(nullptr));
    assert(pool.destroy(pooled_a));
    assert(!pool.destroy(pooled_a));
    auto* pooled_reused = pool.create(40);
    assert(pooled_reused != nullptr && pooled_reused->value == 40);
    assert(pool.active() == 2);
    pool.clear();
    assert(pool.active() == 0 && pool.available() == 2);

    // Phase 34: generation-safe native ECS and typed component storage.
    struct PositionComponent { float x{0.0F}; float y{0.0F}; };
    struct HealthComponent { int value{100}; };
    mo2::EcsWorld ecs;
    const auto ecs_entity = ecs.create();
    assert(ecs.valid(ecs_entity) && ecs.entity_count() == 1);
    auto& ecs_position = ecs.emplace<PositionComponent>(ecs_entity, PositionComponent{3.0F, 4.0F});
    assert(near(ecs_position.x, 3.0F));
    ecs.emplace<HealthComponent>(ecs_entity, HealthComponent{75});
    assert(ecs.has<PositionComponent>(ecs_entity));
    assert(ecs.get<HealthComponent>(ecs_entity)->value == 75);
    assert(ecs.remove<HealthComponent>(ecs_entity));
    assert(!ecs.has<HealthComponent>(ecs_entity));
    assert(ecs.destroy(ecs_entity));
    assert(!ecs.valid(ecs_entity));
    assert(ecs.get<PositionComponent>(ecs_entity) == nullptr);
    assert(!ecs.destroy(ecs_entity));
    const auto recycled_entity = ecs.create();
    assert(recycled_entity.index == ecs_entity.index);
    assert(recycled_entity.generation != ecs_entity.generation);
    assert(!ecs.valid(ecs_entity) && ecs.valid(recycled_entity));
    ecs.emplace<PositionComponent>(recycled_entity, PositionComponent{8.0F, 9.0F});
    ecs.clear();
    assert(ecs.entity_count() == 0 && !ecs.valid(recycled_entity));
    bool rejected_stale_component = false;
    try { ecs.emplace<PositionComponent>(recycled_entity); }
    catch (const std::invalid_argument&) { rejected_stale_component = true; }
    assert(rejected_stale_component);

    // Phase 40: deterministic ECS lifecycle stress and stale-handle checks.
    for (int cycle = 0; cycle < 5000; ++cycle) {
        const auto stress_entity = ecs.create();
        ecs.emplace<PositionComponent>(stress_entity, PositionComponent{static_cast<float>(cycle), 1.0F});
        assert(ecs.get<PositionComponent>(stress_entity)->x == static_cast<float>(cycle));
        assert(ecs.destroy(stress_entity));
        assert(!ecs.valid(stress_entity));
    }
    assert(ecs.entity_count() == 0);


    mo2::Vec3 a{1.0F, 2.0F, 3.0F};
    mo2::Vec3 b{2.0F, 3.0F, 4.0F};
    assert(((a + b) == mo2::Vec3{3.0F, 5.0F, 7.0F}));
    assert(near(mo2::Vec3::dot({1,0,0},{0,1,0}),0.0F));
    assert((mo2::Vec3::cross({1,0,0},{0,1,0}) == mo2::Vec3{0,0,1}));

    mo2::Transform transform;
    transform.position={3.0F,4.0F,5.0F};
    transform.rotation={0.0F,0.0F,90.0F};
    transform.scale={2.0F,3.0F,4.0F};
    const auto world=transform.matrix();
    assert(near(world.at(0,3),3.0F) && near(world.at(1,3),4.0F) && near(world.at(2,3),5.0F));
    assert(near(world.at(0,0),0.0F) && near(world.at(1,0),2.0F));

    const auto perspective=mo2::Mat4::perspective(60.0F,16.0F/9.0F,0.1F,1000.0F);
    assert(perspective.at(0,0)>0.0F && near(perspective.at(3,2),-1.0F));
    const auto ortho=mo2::Mat4::orthographic(-5,5,-5,5,0.1F,100.0F);
    assert(near(ortho.at(0,0),0.2F));

    mo2::Camera camera;
    assert(camera.set_viewport(1280,720));
    assert(near(camera.aspect_ratio,1280.0F/720.0F));
    assert((camera.forward()==mo2::Vec3{0.0F,0.0F,-1.0F}));
    assert(near(camera.view_projection_matrix().at(3,2),-1.0F));
    mo2::Ray ray;
    assert(camera.screen_point_to_ray(640,360,1280,720,ray));
    assert(near(ray.direction.x,0.0F) && near(ray.direction.y,0.0F) && near(ray.direction.z,-1.0F));
    assert(!camera.screen_point_to_ray(-1,20,1280,720,ray));
    camera.projection=mo2::ProjectionType::Orthographic;
    assert(camera.screen_point_to_ray(640,360,1280,720,ray));
    assert(near(ray.direction.z,-1.0F));

    mo2::Scene scene;
    const auto player = scene.create_entity("Joueur");
    assert(scene.entity_count() == 1);
    auto* entity = scene.find_entity(player);
    assert(entity != nullptr);
    assert(entity->name == "Joueur");
    entity->transform.position = {10.0F, 0.0F, 5.0F};
    assert(scene.find_entity(player)->transform.position.x == 10.0F);
    assert(scene.destroy_entity(player));
    assert(!scene.destroy_entity(player));
    assert(scene.find_entity(player) == nullptr);
    assert(scene.entity_count() == 0);

    // Phase 35: scene hierarchy, cycle protection and composed world transforms.
    mo2::Scene hierarchy_scene;
    const auto hierarchy_root = hierarchy_scene.create_entity("Root");
    const auto hierarchy_child = hierarchy_scene.create_entity("Child");
    const auto hierarchy_leaf = hierarchy_scene.create_entity("Leaf");
    hierarchy_scene.find_entity(hierarchy_root)->transform.position = {10.0F, 0.0F, 0.0F};
    hierarchy_scene.find_entity(hierarchy_child)->transform.position = {0.0F, 2.0F, 0.0F};
    hierarchy_scene.find_entity(hierarchy_leaf)->transform.position = {0.0F, 0.0F, 3.0F};
    assert(hierarchy_scene.set_parent(hierarchy_child, hierarchy_root));
    assert(hierarchy_scene.set_parent(hierarchy_leaf, hierarchy_child));
    assert(hierarchy_scene.set_parent(hierarchy_leaf, hierarchy_child)); // idempotent
    assert(!hierarchy_scene.set_parent(hierarchy_root, hierarchy_leaf)); // cycle
    assert(!hierarchy_scene.set_parent(hierarchy_root, hierarchy_root)); // self-parent
    assert(hierarchy_scene.parent_of(hierarchy_leaf) == hierarchy_child);
    assert(hierarchy_scene.children_of(hierarchy_root)->size() == 1);
    const auto leaf_world = hierarchy_scene.world_matrix(hierarchy_leaf);
    assert(leaf_world.has_value());
    assert(near(leaf_world->at(0, 3), 10.0F));
    assert(near(leaf_world->at(1, 3), 2.0F));
    assert(near(leaf_world->at(2, 3), 3.0F));
    assert(hierarchy_scene.clear_parent(hierarchy_leaf));
    assert(!hierarchy_scene.parent_of(hierarchy_leaf).has_value());
    assert(near(hierarchy_scene.world_matrix(hierarchy_leaf)->at(2, 3), 3.0F));
    assert(hierarchy_scene.set_parent(hierarchy_leaf, hierarchy_child));
    assert(hierarchy_scene.destroy_entity(hierarchy_child));
    assert(!hierarchy_scene.parent_of(hierarchy_leaf).has_value());
    assert(hierarchy_scene.find_entity(hierarchy_root) != nullptr);
    assert(hierarchy_scene.find_entity(hierarchy_leaf) != nullptr);
    assert(near(hierarchy_scene.world_matrix(hierarchy_leaf)->at(0, 3), 0.0F));
    assert(!hierarchy_scene.world_matrix(999999).has_value());

    mo2::MeshData triangle;
    triangle.vertices.resize(3);
    triangle.indices = {0, 1, 2};
    assert(mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1, 3};
    assert(!mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1};
    assert(!mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1, 2, 0};
    assert(!mo2::is_valid_mesh(triangle));
    mo2::GpuMesh empty_gpu_mesh;
    assert(!empty_gpu_mesh.valid());

    // Phase 41: renderer API contract is testable without a native GPU context.
    TestRenderBackend render_backend;
    assert(render_backend.backend_type() == mo2::RenderBackendType::Custom);
    assert(render_backend.initialized());
    render_backend.begin_frame(800, 600, {0.1F, 0.2F, 0.3F, 1.0F});
    mo2::RenderMeshHandle abstract_mesh;
    mo2::RenderTextureHandle abstract_texture;
    mo2::MeshData abstract_mesh_data;
    abstract_mesh_data.vertices.resize(3);
    abstract_mesh_data.indices = {0, 1, 2};
    assert(render_backend.create_mesh(abstract_mesh_data, abstract_mesh, nullptr));
    assert(render_backend.create_texture(mo2::TextureData{1, 1, {255, 255, 255, 255}}, abstract_texture, nullptr));
    assert(render_backend.draw_mesh(abstract_mesh, std::array<float, 16>{},
                                    mo2::PbrMaterial{}, mo2::LightingEnvironment{},
                                    mo2::RenderTextureHandle{}, nullptr));
    assert(render_backend.frames == 1 && render_backend.draws == 1);
    render_backend.release_mesh(abstract_mesh);
    render_backend.release_texture(abstract_texture);
    assert(!abstract_mesh && !abstract_texture);
    assert(render_backend.mesh_releases == 1 && render_backend.texture_releases == 1);
    render_backend.shutdown();
    assert(!render_backend.initialized());

    mo2::PbrMaterial pbr;
    assert(mo2::is_valid_material(pbr));
    pbr.metallic = 1.0F;
    pbr.roughness = 0.04F;
    pbr.emissive[1] = 2.0F;
    assert(mo2::is_valid_material(pbr));
    pbr.roughness = 0.0F;
    assert(!mo2::is_valid_material(pbr));
    mo2::TextureData pixel_texture{1, 1, {255, 128, 64, 255}};
    assert(mo2::is_valid_texture(pixel_texture));
    pixel_texture.rgba.pop_back();
    assert(!mo2::is_valid_texture(pixel_texture));
    mo2::GpuTexture empty_texture;
    assert(!empty_texture.valid());
    mo2::LightingEnvironment lighting;
    assert(mo2::is_valid_lighting(lighting));
    lighting.directional_lights.push_back({{0.0F,-1.0F,0.0F},{1.0F,0.9F,0.8F},2.0F,true});
    lighting.point_lights.push_back({{1.0F,2.0F,3.0F},{0.2F,0.5F,1.0F},4.0F,12.0F,true});
    assert(mo2::is_valid_lighting(lighting));
    lighting.point_lights[0].range = 0.0F;
    assert(!mo2::is_valid_lighting(lighting));
    lighting.point_lights[0].range = 12.0F;
    lighting.point_lights.resize(9);
    assert(!mo2::is_valid_lighting(lighting));
    mo2::ShadowMap shadow;
    assert(mo2::is_valid_shadow_map(shadow));
    shadow.enabled = true;
    assert(!mo2::is_valid_shadow_map(shadow));
    shadow.depth_texture = 42;
    shadow.light_view_projection[0] = 1.0F;
    shadow.light_view_projection[5] = 1.0F;
    shadow.light_view_projection[10] = 1.0F;
    shadow.light_view_projection[15] = 1.0F;
    assert(mo2::is_valid_shadow_map(shadow));
    shadow.bias = -1.0F;
    assert(!mo2::is_valid_shadow_map(shadow));


    // Phase 16: native rigid-body simulation, forces, triggers and 2D mode.
    mo2::Scene physics_scene;
    const auto ground_id = physics_scene.create_entity("Ground");
    const auto box_id = physics_scene.create_entity("Box");
    physics_scene.find_entity(box_id)->transform.position = {0.0F, 0.4F, 0.0F};
    mo2::PhysicsWorld physics;
    mo2::RigidBody ground_body; ground_body.type = mo2::BodyType::Static;
    assert(physics.add_body(ground_id, ground_body, {{5.0F, 0.5F, 5.0F}}));
    mo2::RigidBody box_body; box_body.mass = 2.0F; box_body.restitution = 0.5F;
    assert(physics.add_body(box_id, box_body, {{0.5F, 0.5F, 0.5F}}));
    assert(physics.apply_force(box_id, {4.0F, 0.0F, 0.0F}));
    assert(physics.apply_impulse(box_id, {2.0F, 0.0F, 0.0F}));
    const auto physics_contacts = physics.step(physics_scene, 1.0F / 60.0F);
    assert(!physics_contacts.empty());
    assert(physics_contacts.front().entity_a == ground_id);
    assert(physics_contacts.front().entity_b == box_id);
    assert(physics.body(box_id) != nullptr);
    assert(physics.remove_body(box_id));
    assert(physics.body(box_id) == nullptr);

    mo2::PhysicsSettings two_d_settings;
    two_d_settings.dimension = mo2::PhysicsDimension::TwoD;
    two_d_settings.gravity = {0.0F, -10.0F, 0.0F};
    mo2::PhysicsWorld physics_2d(two_d_settings);
    const auto sprite_id = physics_scene.create_entity("Sprite");
    mo2::RigidBody sprite_body;
    assert(physics_2d.add_body(sprite_id, sprite_body, {{0.5F, 0.5F, 0.5F}}));
    assert(physics_2d.apply_force(sprite_id, {0.0F, 10.0F, 0.0F}));
    physics_2d.step(physics_scene, 1.0F / 60.0F);
    assert(near(physics_scene.find_entity(sprite_id)->transform.position.z, 0.0F));

    const auto trigger_a = physics_scene.create_entity("TriggerA");
    const auto trigger_b = physics_scene.create_entity("TriggerB");
    mo2::PhysicsWorld trigger_world;
    mo2::RigidBody trigger_static; trigger_static.type = mo2::BodyType::Static;
    mo2::BoxCollider trigger_shape; trigger_shape.is_trigger = true;
    assert(trigger_world.add_body(trigger_a, trigger_static, trigger_shape));
    assert(trigger_world.add_body(trigger_b, trigger_static, {}));
    const auto trigger_contacts = trigger_world.step(physics_scene, 1.0F / 60.0F);
    assert(!trigger_contacts.empty() && trigger_contacts.front().is_trigger);

    // Phase 17: skeleton validation, interpolation, playback and CPU skinning.
    mo2::Skeleton skeleton;
    mo2::Bone root_bone; root_bone.name="Root";
    mo2::Bone arm_bone; arm_bone.name="Arm"; arm_bone.parent_index=0;
    skeleton.bones={root_bone,arm_bone};
    assert(skeleton.valid());
    assert(skeleton.find_bone("Arm")==1);
    mo2::AnimationClip walk;
    walk.name="Walk"; walk.duration_ticks=10.0; walk.ticks_per_second=10.0;
    mo2::BoneAnimationTrack root_track; root_track.bone_index=0;
    root_track.translations={ {0.0,{0,0,0}}, {10.0,{2,0,0}} };
    mo2::BoneAnimationTrack arm_track; arm_track.bone_index=1;
    arm_track.rotations={ {0.0,{0,0,0,1}}, {10.0,{0,0.7071067F,0,0.7071067F}} };
    walk.tracks={root_track,arm_track};
    assert(walk.valid(skeleton.bones.size()));
    mo2::SkeletalAnimator animator;
    assert(animator.set_model(skeleton,{walk}));
    assert(animator.play("Walk"));
    animator.update(0.5F);
    assert(animator.playing());
    assert(near(animator.pose().skin_matrices[0].at(0,3),1.0F,0.01F));
    mo2::MeshData skinned_source;
    skinned_source.vertices.resize(3);
    skinned_source.indices={0,1,2};
    for(auto& vertex:skinned_source.vertices){vertex.bone_indices[0]=0;vertex.bone_weights[0]=1.0F;}
    mo2::MeshData skinned_output;
    assert(mo2::skin_mesh(skinned_source,animator.pose(),skinned_output));
    assert(near(skinned_output.vertices[0].position[0],1.0F,0.01F));
    assert(near(skinned_output.vertices[0].bone_weights[0],0.0F));
    assert(animator.play("Walk",true,0.2F));
    animator.update(0.1F);
    assert(animator.pose().valid());

    // Phase 18: A* navigation, steering and behavior tree execution.
    mo2::ai::NavigationGrid nav(8, 8, 1.0F);
    assert(nav.valid());
    assert(nav.set_walkable({3, 0}, false));
    assert(nav.set_walkable({3, 1}, false));
    const auto path = nav.find_path({0, 0}, {7, 0});
    assert((!path.empty() && path.front() == mo2::ai::GridCell{0, 0}));
    assert((path.back() == mo2::ai::GridCell{7, 0}));
    assert(nav.find_path({0, 0}, {3, 0}).empty());
    assert(!nav.set_walkable({-1, 0}, false));
    mo2::ai::SteeringAgent agent;
    agent.position = {0, 0, 0};
    agent.max_speed = 3.0F;
    agent.max_acceleration = 8.0F;
    const auto steering = mo2::ai::seek(agent, {10, 0, 0});
    assert(steering.x > 0.0F && near(steering.y, 0.0F));
    mo2::ai::integrate(agent, steering, 0.1F);
    assert(agent.position.x > 0.0F);
    assert(mo2::ai::flee(agent, {10, 0, 0}).x < 0.0F);
    assert(mo2::ai::arrive(agent, agent.position).length() <= agent.max_acceleration);
    int action_count = 0;
    mo2::ai::Composite sequence(mo2::ai::Composite::Kind::Sequence);
    sequence.add([&](float) { ++action_count; return mo2::ai::NodeStatus::Success; });
    int running_ticks = 0;
    sequence.add([&](float) { ++action_count; return ++running_ticks == 1 ? mo2::ai::NodeStatus::Running : mo2::ai::NodeStatus::Success; });
    assert(sequence.tick(0.016F) == mo2::ai::NodeStatus::Running);
    sequence.add([&](float) { ++action_count; return mo2::ai::NodeStatus::Success; });
    assert(sequence.tick(0.016F) == mo2::ai::NodeStatus::Success);
    assert(action_count == 4);
    mo2::ai::Composite selector(mo2::ai::Composite::Kind::Selector);
    selector.add([](float) { return mo2::ai::NodeStatus::Failure; });
    selector.add([](float) { return mo2::ai::NodeStatus::Success; });
    assert(selector.tick(0.016F) == mo2::ai::NodeStatus::Success);


    // Phase 19: native audio source validation, buses, spatial mix and backend contract.
    TestAudioBackend audio_backend;
    mo2::audio::AudioEngine audio(&audio_backend);
    mo2::audio::AudioSource sound;
    sound.asset = "audio/footstep.ogg";
    sound.volume = 0.8F;
    sound.spatial.enabled = true;
    sound.spatial.min_distance = 1.0F;
    sound.spatial.max_distance = 20.0F;
    sound.position = {0, 0, -5};
    assert(mo2::audio::valid_source(sound));
    assert(!mo2::audio::valid_source(mo2::audio::AudioSource{}));
    mo2::audio::BusState sfx_bus; sfx_bus.volume = 0.5F; sfx_bus.reverb_send = 0.2F;
    assert(audio.set_bus(mo2::audio::Bus::Sfx, sfx_bus));
    assert(!audio.set_bus(mo2::audio::Bus::Music, mo2::audio::BusState{2.0F,false,20000.0F,0.0F}));
    const auto spatial = mo2::audio::calculate_spatial({}, sound);
    assert(spatial.gain > 0.0F && spatial.gain < 1.0F);
    const auto voice = audio.play(sound);
    assert(voice != 0 && audio.active_voice_count() == 1 && audio_backend.plays == 1);
    assert(near(audio_backend.last.gain, sound.volume * spatial.gain * 0.5F));
    assert(audio.pause(voice, true));
    audio.update_source_position(voice, {0, 0, -10});
    assert(audio_backend.updates == 1);
    assert(audio.stop(voice) && audio.active_voice_count() == 0 && audio_backend.stops == 1);
    assert(!audio.stop(voice));
    mo2::audio::BusState master; master.muted = true;
    assert(audio.set_bus(mo2::audio::Bus::Master, master));
    const auto muted_voice = audio.play(sound);
    assert(muted_voice != 0 && near(audio_backend.last.gain, 0.0F));
    assert(audio.stop(muted_voice));

    // Phase 36: typed, normalized-path resource cache.
    struct CachedResource { int payload{0}; };
    struct OtherCachedResource { int payload{0}; };
    mo2::ResourceManager resources;
    int resource_loader_calls = 0;
    const auto resource_path = std::filesystem::temp_directory_path() / "mo2_cache" / "asset.bin";
    const auto resource_alias = resource_path.parent_path() / "." / resource_path.filename();
    const auto cached_resource = resources.load<CachedResource>(resource_path, [&] {
        ++resource_loader_calls; return CachedResource{42};
    });
    const auto cached_again = resources.load<CachedResource>(resource_alias, [&] {
        ++resource_loader_calls; return CachedResource{99};
    });
    assert(cached_resource == cached_again && cached_again->payload == 42 && resource_loader_calls == 1);
    assert(resources.get<CachedResource>(resource_path) == cached_resource);
    assert(resources.contains(resource_path));
    const auto other_type = resources.load<OtherCachedResource>(resource_path, [] { return OtherCachedResource{7}; });
    assert(other_type->payload == 7 && resources.size() == 2);
    auto resource_stats = resources.stats();
    assert(resource_stats.hits == 1 && resource_stats.misses == 2 && resource_stats.loads == 2 && resource_stats.entries == 2);
    assert(resources.unload<CachedResource>(resource_path));
    assert(!resources.get<CachedResource>(resource_path));
    assert(resources.get<OtherCachedResource>(resource_path) == other_type && resources.size() == 1);
    resources.clear();
    assert(resources.size() == 0 && !resources.contains(resource_path));
    resource_stats = resources.stats();
    assert(resource_stats.unloads == 2 && resource_stats.entries == 0);

    // Phase 37: typed event subscriptions, removal, counting and reentrant publication.
    struct PlayerSpawnedEvent { int entity_id; };
    struct ScoreChangedEvent { int score; };
    mo2::EventBus events;
    int spawn_notifications = 0;
    int observed_entity = 0;
    const auto spawn_listener_a = events.subscribe<PlayerSpawnedEvent>([&](const PlayerSpawnedEvent& event) {
        ++spawn_notifications;
        observed_entity = event.entity_id;
    });
    const auto spawn_listener_b = events.subscribe<PlayerSpawnedEvent>([&](const PlayerSpawnedEvent&) {
        ++spawn_notifications;
    });
    int score_notifications = 0;
    const auto score_listener = events.subscribe<ScoreChangedEvent>([&](const ScoreChangedEvent& event) {
        score_notifications += event.score;
    });
    assert(events.subscriber_count<PlayerSpawnedEvent>() == 2);
    assert(events.subscriber_count<ScoreChangedEvent>() == 1);
    assert(events.subscriber_count() == 3);
    assert(events.publish(PlayerSpawnedEvent{17}) == 2);
    assert(spawn_notifications == 2 && observed_entity == 17);
    assert(events.publish(ScoreChangedEvent{5}) == 1 && score_notifications == 5);
    assert(events.unsubscribe(spawn_listener_a));
    assert(!events.unsubscribe(spawn_listener_a));
    assert(events.publish(PlayerSpawnedEvent{21}) == 1);
    assert(spawn_notifications == 3 && observed_entity == 17);
    assert(events.unsubscribe(spawn_listener_b));
    assert(events.unsubscribe(score_listener));
    assert(events.subscriber_count() == 0);
    assert(events.publish(ScoreChangedEvent{10}) == 0);

    mo2::EventBus reentrant_events;
    int nested_notifications = 0;
    reentrant_events.subscribe<PlayerSpawnedEvent>([&](const PlayerSpawnedEvent&) {
        ++nested_notifications;
        reentrant_events.publish(ScoreChangedEvent{1});
    });
    reentrant_events.subscribe<ScoreChangedEvent>([&](const ScoreChangedEvent& event) {
        nested_notifications += event.score;
    });
    assert(reentrant_events.publish(PlayerSpawnedEvent{1}) == 1);
    assert(nested_notifications == 2); // Nested publish does not deadlock.
    reentrant_events.clear();
    assert(reentrant_events.subscriber_count() == 0);

    // Phase 38: fixed-size worker pool, futures, draining shutdown and error propagation.
    mo2::TaskSystem tasks(2);
    assert(tasks.worker_count() == 2);
    std::atomic<int> completed_tasks{0};
    std::vector<std::future<int>> task_results;
    for (int i = 0; i < 8; ++i) {
        task_results.push_back(tasks.submit([&completed_tasks, i] {
            ++completed_tasks;
            return i * i;
        }));
    }
    auto argument_task = tasks.submit([](int left, int right) { return left + right; }, 19, 23);
    auto exception_task = tasks.submit([]() -> int { throw std::runtime_error("task failure"); });
    tasks.wait_idle();
    for (int i = 0; i < 8; ++i) assert(task_results[static_cast<std::size_t>(i)].get() == i * i);
    assert(argument_task.get() == 42);
    bool task_exception_observed = false;
    try { (void)exception_task.get(); }
    catch (const std::runtime_error&) { task_exception_observed = true; }
    assert(task_exception_observed);
    assert(completed_tasks == 8);
    assert(tasks.pending_count() == 0 && tasks.active_count() == 0);
    tasks.shutdown();
    assert(tasks.stopping());
    bool rejected_task = false;
    try { (void)tasks.submit([] { return 1; }); }
    catch (const std::runtime_error&) { rejected_task = true; }
    assert(rejected_task);

    mo2::TaskSystem draining_tasks(1);
    std::atomic<int> drained_count{0};
    std::vector<std::future<void>> draining_futures;
    for (int i = 0; i < 5; ++i) {
        draining_futures.push_back(draining_tasks.submit([&drained_count] { ++drained_count; }));
    }
    draining_tasks.shutdown(); // Accepted work is completed before workers exit.
    for (auto& result : draining_futures) result.get();
    assert(drained_count == 5);

    // Phase 39: structured results, configurable logging and typed in-memory settings.
    mo2::Result<int> successful_result(42);
    assert(successful_result && successful_result.value() == 42);
    mo2::Result<int> failed_result(mo2::Error{mo2::ErrorCode::InvalidArgument, "bad value", "test"});
    assert(!failed_result && failed_result.error().code == mo2::ErrorCode::InvalidArgument);
    mo2::Result<void> successful_operation;
    assert(successful_operation);

    mo2::Logger logger;
    std::vector<std::string> log_messages;
    const auto log_sink = logger.add_sink([&log_messages](const mo2::LogRecord& record) {
        log_messages.push_back(record.category + ":" + record.message);
    });
    assert(log_sink != 0 && logger.sink_count() == 1);
    assert(!logger.log(mo2::LogLevel::Debug, "hidden")); // Default threshold is Info.
    assert(logger.log(mo2::LogLevel::Info, "ready", "runtime"));
    assert(log_messages.size() == 1 && log_messages[0] == "runtime:ready");
    logger.set_level(mo2::LogLevel::Warning);
    assert(!logger.log(mo2::LogLevel::Info, "filtered"));
    assert(logger.log(mo2::LogLevel::Error, "failure"));
    assert(log_messages.size() == 2);
    assert(logger.remove_sink(log_sink) && !logger.remove_sink(log_sink));
    assert(!logger.log(mo2::LogLevel::Critical, "no sink"));

    mo2::ConfigStore config;
    config.set("window.width", "1280");
    config.set("render.scale", "0.75");
    config.set("audio.enabled", "true");
    config.set("window.title", "Mo2-3D");
    assert(config.size() == 4 && config.contains("window.width"));
    assert(config.get_int("window.width").value() == 1280);
    assert(near(static_cast<float>(config.get_double("render.scale").value()), 0.75F));
    assert(config.get_bool("audio.enabled").value());
    assert(config.get_string("window.title").value() == "Mo2-3D");
    config.set("invalid.number", "12x");
    assert(!config.get_int("invalid.number"));
    assert(config.get_int("missing.key").error().code == mo2::ErrorCode::NotFound);
    assert(config.erase("window.title") && !config.erase("window.title"));
    config.clear();
    assert(config.size() == 0);

    const auto obj_path=std::filesystem::temp_directory_path()/"mo2_phase13_triangle.obj";
    {
        std::ofstream obj(obj_path);
        obj << "v 0 0 0 1 0 0\n"
               "v 1 0 0 0 1 0\n"
               "v 1 1 0 0 0 1\n"
               "v 0 1 0\n"
               "f 1 2 3 4\n";
    }
    assert(mo2::model_format_supported(obj_path));
    assert(!mo2::model_format_requires_assimp(obj_path));
    const auto imported=mo2::import_model(obj_path);
    assert(imported.success());
    assert(imported.format=="obj");
    assert(imported.meshes.size()==1);
    assert(imported.meshes[0].vertices.size()==6);
    assert(imported.meshes[0].indices.size()==6);
    assert(near(imported.meshes[0].vertices[0].color[0],1.0F));
    std::filesystem::remove(obj_path);

    const std::filesystem::path glb_path("example.glb");
    assert(mo2::model_format_supported(glb_path));
    assert(mo2::model_format_requires_assimp(glb_path));

    // Phase 23: load a real native extension, validate ABI and unload its registrations.
    if (argc > 1) {
        std::vector<std::string> plugin_logs;
        mo2::plugins::PluginManager plugins(
            [&plugin_logs](int, const std::string& message) { plugin_logs.push_back(message); });
        std::string plugin_error;
        assert(plugins.load(argv[1], plugin_error));
        const auto loaded = plugins.loaded_plugins();
        assert(loaded.size() == 1);
        assert(loaded.front().id == "mo2.sample.extension");
        assert(loaded.front().version == "1.0.0");
        const auto component_types = plugins.component_types();
        assert(component_types.size() == 1);
        assert(component_types.front() == "SampleExtensionComponent");
        const auto registered = plugins.registered_components();
        assert(registered.size() == 1);
        assert(registered.front().description.find("sample native plugin") != std::string::npos);
        assert(registered.front().plugin_id == "mo2.sample.extension");
        assert(!plugin_logs.empty());
        assert(!plugins.load(argv[1], plugin_error)); // Duplicate plugin id is rejected.
        assert(plugins.unload("mo2.sample.extension", plugin_error));
        assert(plugins.loaded_plugins().empty());
        assert(plugins.component_types().empty());
        assert(!plugins.unload("mo2.sample.extension", plugin_error));
    }

    // Phase 48: bounded particle simulation and post-processing settings validation.
    mo2::ParticleSystem particles(4);
    mo2::ParticleEmitterSettings emitter;
    emitter.origin = {1.0F, 2.0F, 3.0F};
    emitter.initial_velocity = {2.0F, 0.0F, 0.0F};
    emitter.gravity = {0.0F, -10.0F, 0.0F};
    emitter.lifetime = 0.5F;
    assert(mo2::is_valid_particle_emitter(emitter));
    assert(particles.emit(emitter, 3));
    assert(particles.size() == 3 && particles.capacity() == 4);
    assert(!particles.emit(emitter, 2)); // Capacity bounds the accepted count.
    assert(particles.size() == 4);
    particles.update(0.1F);
    assert(near(particles.particles()[0].position[0], 1.2F));
    assert(near(particles.particles()[0].velocity[1], -1.0F));
    assert(near(particles.particles()[0].position[1], 1.9F));
    particles.update(0.41F);
    assert(particles.size() == 0); // Expired particles are removed.
    bool invalid_particle_delta = false;
    try { particles.update(-0.1F); }
    catch (const std::invalid_argument&) { invalid_particle_delta = true; }
    assert(invalid_particle_delta);
    particles.clear();
    emitter.color[0] = 2.0F;
    assert(!mo2::is_valid_particle_emitter(emitter));

    mo2::PostProcessSettings post_process;
    assert(mo2::is_valid_post_process_settings(post_process));
    post_process.tone_mapping = mo2::ToneMapping::Reinhard;
    post_process.bloom_enabled = true;
    post_process.bloom_intensity = 1.5F;
    assert(mo2::is_valid_post_process_settings(post_process));
    post_process.chromatic_aberration = 2.0F;
    assert(!mo2::is_valid_post_process_settings(post_process));

    return 0;
}
