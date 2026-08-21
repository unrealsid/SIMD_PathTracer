cmake_minimum_required(VERSION 4.2)
project(SIMD_PathTracer)

set(CMAKE_CXX_STANDARD 26)

find_package(glm CONFIG REQUIRED)

set(PATHTRACING_SOURCES
        source/camera.cpp
        source/color.cpp
        source/consts.cpp
        source/frame_view.cpp
        source/intrinsics_vec3.cpp
        source/ray.cpp
        source/sphere.cpp
        source/world.cpp
        source/interval.cpp
        source/utils.cpp
        source/vector_path_tracer.cpp
        source/material.cpp
        source/scene.cpp)

set(PATHTRACING_HEADERS
        include/camera.h
        include/color.h
        include/consts.h
        include/frame_view.h
        include/intrinsics_vec3.h
        include/ray.h
        include/sphere.h
        include/world.h
        include/interval.h
        include/utils.h
        include/vector_path_tracer.h
        include/material.h
        include/scene.h)

add_executable(SIMD_PathTracer
        source/main.cpp
        ${PATHTRACING_SOURCES}
        ${PATHTRACING_HEADERS})

target_include_directories(SIMD_PathTracer PRIVATE include)
target_link_libraries(SIMD_PathTracer PRIVATE glm::glm)

add_executable(PathTracingViewer
        source/viewer_main.cpp
        ${PATHTRACING_SOURCES}
        ${PATHTRACING_HEADERS})

target_include_directories(PathTracingViewer PRIVATE include)
target_link_libraries(PathTracingViewer PRIVATE glm::glm gdi32 user32)

# Emit an assembly listing (.cod) next to the object files so the SIMD loops can
# be checked for register spills. Only meaningful on an optimised build.
#
# /Zi and /DEBUG emit a PDB without changing codegen, so a profiler can map
# samples back to source lines in an optimised build.
# /arch:AVX2 switches the SSE intrinsics to their VEX encodings, which are three operand
# and so drop the register-to-register copies the two operand SSE forms force. It costs no
# compatibility here: _mm_fmadd_ps has no legacy encoding, so the binary already required an
# FMA3 capable CPU (Haswell, 2013) before this was turned on.
if (MSVC)
    target_compile_options(SIMD_PathTracer PRIVATE /arch:AVX2 /FAsc /Zi)
    target_link_options(SIMD_PathTracer PRIVATE /DEBUG)

    target_compile_options(PathTracingViewer PRIVATE /arch:AVX2 /FAsc /Zi)
    target_link_options(PathTracingViewer PRIVATE /DEBUG)
endif ()

# Let the linker inline across translation units. The vec3x4 helpers live in
# their own .cpp, so without this every dot/normalize/subtract is a real call
# with the 48 byte struct passed through memory.
set_property(TARGET SIMD_PathTracer PathTracingViewer
        PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
