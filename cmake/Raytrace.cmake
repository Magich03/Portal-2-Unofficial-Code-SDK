# Source runtime core. BSP authoring (trace3.cpp) still requires bsplib integration.
add_library(portal2_raytrace STATIC EXCLUDE_FROM_ALL
    src/raytrace/raytrace.cpp src/raytrace/trace2.cpp src/raytrace/triangle_vertices.cpp src/raytrace/serialization_size.cpp src/raytrace/serialize.cpp)
target_include_directories(portal2_raytrace PRIVATE src/public src/public/tier0 src/public/tier1 src/common)
target_compile_definitions(portal2_raytrace PRIVATE WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32
    PORTAL2_NATIVE RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
    "$<$<CONFIG:Debug>:_DEBUG;DEBUG>")
target_compile_options(portal2_raytrace PRIVATE /W3 /MP2 /fp:strict /GR /Zc:forScope /arch:SSE2)
