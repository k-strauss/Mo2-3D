add_library(mo2_native_core
    src/scene.cpp
    src/camera.cpp
    src/opengl_renderer.cpp
    src/model_importer.cpp
    src/material.cpp
    src/lighting.cpp
    src/physics_world.cpp
    src/skeletal_animation.cpp
    src/navigation.cpp
    src/audio_engine.cpp
    src/plugin_manager.cpp
)
target_include_directories(mo2_native_core PUBLIC include)
target_compile_features(mo2_native_core PUBLIC cxx_std_20)
if(CMAKE_DL_LIBS)
    target_link_libraries(mo2_native_core PRIVATE ${CMAKE_DL_LIBS})
endif()
set_target_properties(mo2_native_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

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

    add_executable(mo2_native_core_tests tests/core_tests.cpp)
    target_link_libraries(mo2_native_core_tests PRIVATE mo2_native_core)
    if(MSVC)
        target_compile_options(mo2_native_core_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(mo2_native_core_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME mo2_native_core_tests
        COMMAND mo2_native_core_tests $<TARGET_FILE:mo2_sample_plugin>)
endif()
