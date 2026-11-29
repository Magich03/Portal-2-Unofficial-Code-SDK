# Rebuild the available response-rules implementation instead of linking the
# bundled prebuilt runtime. Uses the same public types as its game callers.
add_library(responserules_runtime STATIC
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/criteriaset.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/response_system.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/response_types.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/response_types_internal.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/rr_convars.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/rr_response.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/rr_speechconcept.cpp"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime/rrrlib.cpp"
)
target_include_directories(responserules_runtime PRIVATE
    "${PROJECT_SOURCE_DIR}/src/common"
    "${PROJECT_SOURCE_DIR}/src/public"
    "${PROJECT_SOURCE_DIR}/src/public/tier0"
    "${PROJECT_SOURCE_DIR}/src/public/tier1"
    "${PROJECT_SOURCE_DIR}/src/responserules/runtime"
)
target_compile_definitions(responserules_runtime PRIVATE
    WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32 PORTAL2_NATIVE
    RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
    "$<$<CONFIG:Debug>:_DEBUG;DEBUG>"
)
target_compile_options(responserules_runtime PRIVATE /W3 /MP2 /fp:fast /GR /Zc:forScope /arch:SSE)
