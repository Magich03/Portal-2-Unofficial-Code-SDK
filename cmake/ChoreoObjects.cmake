# Runtime choreography implementation. Scene-image authoring tools remain a
# separate migration gap: sceneimage.cpp needs unavailable cmdlib/scriplib/LZMA.
add_library(choreoobjects STATIC
    src/game/shared/choreoactor.cpp
    src/game/shared/choreochannel.cpp
    src/game/shared/choreoevent.cpp
    src/game/shared/choreoscene.cpp)
target_include_directories(choreoobjects PRIVATE
    src/common src/public src/public/tier0 src/public/tier1 src/game/shared)
target_compile_definitions(choreoobjects PRIVATE
    WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32 PORTAL2_NATIVE
    RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
    "$<$<CONFIG:Debug>:_DEBUG;DEBUG>")
target_compile_options(choreoobjects PRIVATE /W3 /MP2 /fp:fast /GR /Zc:forScope /arch:SSE)
