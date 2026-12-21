add_library(mo2_native_core
    src/build_info.cpp
    src/runtime.cpp
    src/memory_arena.cpp
    src/scene.cpp
    src/camera.cpp
    src/opengl_renderer.cpp
    src/render_backend.cpp
    src/vulkan_device.cpp
    src/directx12_device.cpp
    src/model_importer.cpp
    src/material.cpp
    src/pbr_pipeline.cpp
    src/lighting.cpp
    src/terrain.cpp
    src/effects.cpp
    src/gpu_selection.cpp
    src/physics_world.cpp
    src/physics_backend.cpp
    src/collision.cpp
    src/joints.cpp
    src/vehicle_cloth.cpp
    src/skeletal_animation.cpp
    src/gpu_skinning.cpp
    src/inverse_kinematics.cpp
    src/blend_shapes.cpp
    src/nav_mesh.cpp
    src/perception.cpp
    src/navigation.cpp
    src/audio_engine.cpp
    src/plugin_manager.cpp
)
add_library(Mo2::NativeCore ALIAS mo2_native_core)

option(MO2_ENABLE_VULKAN "Enable the optional Vulkan device backend" ON)
if(MO2_ENABLE_VULKAN)
    find_package(Vulkan QUIET)
    if(Vulkan_FOUND AND TARGET Vulkan::Vulkan)
        target_link_libraries(mo2_native_core PRIVATE Vulkan::Vulkan)
        target_compile_definitions(mo2_native_core PRIVATE MO2_HAS_VULKAN=1)
        message(STATUS "Mo2-3D Vulkan device backend enabled.")
    else()
        message(STATUS "Vulkan SDK not found: Vulkan device initialization disabled.")
    endif()
endif()

target_include_directories(mo2_native_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(mo2_native_core PUBLIC cxx_std_20)
target_compile_definitions(mo2_native_core PUBLIC
    MO2_NATIVE_ARCHITECTURE_VERSION="${PROJECT_VERSION}-dev"
    MO2_ENGINE_VERSION="2.0.0-dev"
    MO2_LANGUAGE_VERSION="1.0.4"
    MO2_BUILD_TYPE="$<CONFIG>"
)
if(CMAKE_DL_LIBS)
    target_link_libraries(mo2_native_core PRIVATE ${CMAKE_DL_LIBS})
endif()
set_target_properties(mo2_native_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    FOLDER "Mo2-3D/Native"
)

if(MO2_ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(mo2_native_core PRIVATE /W4 /permissive-)
    else()
        target_compile_options(mo2_native_core PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

option(MO2_ENABLE_ASSIMP "Enable GLTF, GLB and FBX model importing through Assimp" ON)
if(MO2_ENABLE_ASSIMP)
    find_package(assimp QUIET CONFIG)
    if(TARGET assimp::assimp)
        target_link_libraries(mo2_native_core PRIVATE assimp::assimp)
        target_compile_definitions(mo2_native_core PRIVATE MO2_HAS_ASSIMP=1)
    elseif(TARGET assimp)
        target_link_libraries(mo2_native_core PRIVATE assimp)
        target_compile_definitions(mo2_native_core PRIVATE MO2_HAS_ASSIMP=1)
    else()
        message(STATUS "Assimp not found: built-in OBJ importer enabled; glTF/GLB/FBX import disabled.")
    endif()
endif()

if(MO2_BUILD_NATIVE_TESTS)
    enable_testing()
    add_library(mo2_sample_plugin MODULE tests/sample_plugin.cpp)
    target_include_directories(mo2_sample_plugin PRIVATE include)
    target_compile_features(mo2_sample_plugin PRIVATE cxx_std_20)
    set_target_properties(mo2_sample_plugin PROPERTIES FOLDER "Mo2-3D/Tests")

    add_executable(mo2_native_core_tests tests/core_tests.cpp)
    target_link_libraries(mo2_native_core_tests PRIVATE Mo2::NativeCore)
    set_target_properties(mo2_native_core_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_native_core_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_native_core_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_native_core_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_native_core_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_native_core_tests
        COMMAND mo2_native_core_tests $<TARGET_FILE:mo2_sample_plugin>)

    add_executable(mo2_render_optimization_tests tests/render_optimization_tests.cpp)
    target_link_libraries(mo2_render_optimization_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_render_optimization_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_render_optimization_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_render_optimization_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_render_optimization_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_render_optimization_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_render_optimization_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_render_optimization_tests COMMAND mo2_render_optimization_tests)

    add_executable(mo2_gpu_selection_tests tests/gpu_selection_tests.cpp)
    target_link_libraries(mo2_gpu_selection_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_gpu_selection_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_gpu_selection_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_gpu_selection_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_gpu_selection_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_gpu_selection_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_gpu_selection_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_gpu_selection_tests COMMAND mo2_gpu_selection_tests)

    add_executable(mo2_physics_backend_tests tests/physics_backend_tests.cpp)
    target_link_libraries(mo2_physics_backend_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_physics_backend_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_physics_backend_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_physics_backend_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_physics_backend_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_physics_backend_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_physics_backend_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_physics_backend_tests COMMAND mo2_physics_backend_tests)

    add_executable(mo2_joints_tests tests/joints_tests.cpp)
    target_link_libraries(mo2_joints_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_joints_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_joints_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_joints_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_joints_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_joints_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_joints_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_joints_tests COMMAND mo2_joints_tests)

    add_executable(mo2_vehicle_cloth_tests tests/vehicle_cloth_tests.cpp)
    target_link_libraries(mo2_vehicle_cloth_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_vehicle_cloth_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_vehicle_cloth_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_vehicle_cloth_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_vehicle_cloth_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_vehicle_cloth_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_vehicle_cloth_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_vehicle_cloth_tests COMMAND mo2_vehicle_cloth_tests)

    add_executable(mo2_gpu_skinning_tests tests/gpu_skinning_tests.cpp)
    target_link_libraries(mo2_gpu_skinning_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_gpu_skinning_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_gpu_skinning_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_gpu_skinning_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_gpu_skinning_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_gpu_skinning_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_gpu_skinning_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_gpu_skinning_tests COMMAND mo2_gpu_skinning_tests)

    add_executable(mo2_inverse_kinematics_tests tests/inverse_kinematics_tests.cpp)
    target_link_libraries(mo2_inverse_kinematics_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_inverse_kinematics_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_inverse_kinematics_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_inverse_kinematics_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_inverse_kinematics_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_inverse_kinematics_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_inverse_kinematics_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_inverse_kinematics_tests COMMAND mo2_inverse_kinematics_tests)

    add_executable(mo2_blend_shapes_tests tests/blend_shapes_tests.cpp)
    target_link_libraries(mo2_blend_shapes_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_blend_shapes_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_blend_shapes_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_blend_shapes_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_blend_shapes_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_blend_shapes_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_blend_shapes_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_blend_shapes_tests COMMAND mo2_blend_shapes_tests)

    add_executable(mo2_nav_mesh_tests tests/nav_mesh_tests.cpp)
    target_link_libraries(mo2_nav_mesh_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_nav_mesh_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_nav_mesh_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_nav_mesh_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_nav_mesh_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_nav_mesh_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_nav_mesh_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_nav_mesh_tests COMMAND mo2_nav_mesh_tests)

    add_executable(mo2_perception_tests tests/perception_tests.cpp)
    target_link_libraries(mo2_perception_tests PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_perception_tests PRIVATE cxx_std_20)
    set_target_properties(mo2_perception_tests PROPERTIES FOLDER "Mo2-3D/Tests")
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_perception_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_perception_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(MSVC)
        target_compile_options(mo2_perception_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_perception_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_perception_tests COMMAND mo2_perception_tests)
endif()


if(MO2_BUILD_BENCHMARKS)
    add_executable(mo2_native_benchmarks benchmarks/core_benchmarks.cpp)
    target_link_libraries(mo2_native_benchmarks PRIVATE Mo2::NativeCore)
    target_compile_features(mo2_native_benchmarks PRIVATE cxx_std_20)
    set_target_properties(mo2_native_benchmarks PROPERTIES
        CXX_EXTENSIONS OFF
        FOLDER "Mo2-3D/Benchmarks"
    )
    if(MO2_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(mo2_native_benchmarks PRIVATE /W4 /permissive-)
        else()
            target_compile_options(mo2_native_benchmarks PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
endif()

if(WIN32)
    target_link_libraries(mo2_native_core PRIVATE d3d12 dxgi)
    target_compile_definitions(mo2_native_core PRIVATE MO2_HAS_DIRECTX12=1)
    message(STATUS "Mo2-3D Direct3D 12 device bootstrap enabled.")
else()
    message(STATUS "Direct3D 12 is Windows-only; device bootstrap disabled.")
endif()

if(APPLE)
    enable_language(OBJCXX)
    target_sources(mo2_native_core PRIVATE src/metal_device.mm)
    set_source_files_properties(src/metal_device.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    find_library(MO2_FOUNDATION_FRAMEWORK Foundation REQUIRED)
    find_library(MO2_METAL_FRAMEWORK Metal REQUIRED)
    target_link_libraries(mo2_native_core PRIVATE ${MO2_FOUNDATION_FRAMEWORK} ${MO2_METAL_FRAMEWORK})
    target_compile_definitions(mo2_native_core PRIVATE MO2_HAS_METAL=1)
    message(STATUS "Mo2-3D Metal device bootstrap enabled.")
else()
    message(STATUS "Metal is macOS-only; device bootstrap disabled.")
endif()
