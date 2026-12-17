add_library(mo2_native_core
    src/scene.cpp
    src/camera.cpp
    src/opengl_renderer.cpp
)
target_include_directories(mo2_native_core PUBLIC include)
target_compile_features(mo2_native_core PUBLIC cxx_std_20)
set_target_properties(mo2_native_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(MO2_BUILD_NATIVE_TESTS)
    enable_testing()
    add_executable(mo2_native_core_tests tests/core_tests.cpp)
    target_link_libraries(mo2_native_core_tests PRIVATE mo2_native_core)
    add_test(NAME mo2_native_core_tests COMMAND mo2_native_core_tests)
endif()
