cmake_minimum_required(VERSION 3.16)
project(ParcTracerRendering LANGUAGES CXX)

add_library(parc_tracer src/particle_renderer.cpp)
target_include_directories(parc_tracer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(parc_tracer PUBLIC cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_executable(particle_renderer_tests tests/test_particle_renderer.cpp)
    target_link_libraries(particle_renderer_tests PRIVATE parc_tracer)
    add_test(NAME particle_renderer_tests COMMAND particle_renderer_tests)

    add_executable(renderer_regressions tests/test_renderer_regressions.cpp)
    target_link_libraries(renderer_regressions PRIVATE parc_tracer)
    add_test(NAME renderer_regressions COMMAND renderer_regressions)
endif()

add_executable(particle_tracer_example examples/basic.cpp)
target_link_libraries(particle_tracer_example PRIVATE parc_tracer)
