# Native shader support is isolated while the shader compiler pipeline and
# engine-facing layouts are validated. Nothing here is staged into the game.
set(P2_SHADER_REFERENCE "${PORTAL2_REFERENCE_DIR}")
add_library(portal2_shaderlib_native STATIC EXCLUDE_FROM_ALL
    "${P2_SHADER_REFERENCE}/materialsystem/shaderlib/baseshader.cpp"
    "${P2_SHADER_REFERENCE}/materialsystem/shaderlib/shaderdll.cpp"
    "${P2_SHADER_REFERENCE}/materialsystem/shaderlib/shaderlib_cvar.cpp")
target_include_directories(portal2_shaderlib_native PRIVATE
    "${PROJECT_SOURCE_DIR}/src/shaders/include"
    "${P2_SHADER_REFERENCE}/public"
    "${P2_SHADER_REFERENCE}/public/tier0"
    "${P2_SHADER_REFERENCE}/public/tier1"
    "${P2_SHADER_REFERENCE}/materialsystem"
    "${P2_SHADER_REFERENCE}/materialsystem/shaderlib")
target_compile_definitions(portal2_shaderlib_native PRIVATE
    WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32
    FAST_MATERIALVAR_ACCESS RAD_TELEMETRY_DISABLED
    _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
target_compile_options(portal2_shaderlib_native PRIVATE /W3 /fp:fast /GR /Zc:forScope /arch:SSE)
# MSVC searches the quoted-include ancestor directories before /I paths.
# Load the verified native declaration before reference headers can select
# their older local copy through that search rule.
set(P2_SHADER_NATIVE_MATERIAL_HEADER "${PROJECT_SOURCE_DIR}/src/shaders/include/materialsystem/imaterialsystem.h")
target_compile_options(portal2_shaderlib_native PRIVATE "/FI${P2_SHADER_NATIVE_MATERIAL_HEADER}")

find_package(Python3 COMPONENTS Interpreter QUIET)
find_program(P2_SHADER_PERL NAMES perl HINTS "C:/Program Files/Git/usr/bin")
if(Python3_Interpreter_FOUND AND P2_SHADER_PERL)
    set(P2_SHADER_WORK "${PROJECT_BINARY_DIR}/native-shaders")
    file(GLOB P2_SHADER_PREP_INPUTS CONFIGURE_DEPENDS
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/*.fxc"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/*.vsh"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/*.psh"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/*.h"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/*.txt"
        "${P2_SHADER_REFERENCE}/devtools/bin/*prep.pl"
        "${P2_SHADER_REFERENCE}/devtools/bin/valve_perl_helpers.pl")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/tools/prepare_native_shaders.py"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/stdshader_dx9_20b.txt"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/stdshader_dx9_30.txt"
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders/stdshader_dx9_20b_new.txt")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/prepare_native_shaders.py"
        --perl "${P2_SHADER_PERL}" --output "${P2_SHADER_WORK}" --list-headers
        RESULT_VARIABLE P2_SHADER_LIST_RESULT OUTPUT_VARIABLE P2_SHADER_HEADER_JSON)
    if(NOT P2_SHADER_LIST_RESULT EQUAL 0)
        message(FATAL_ERROR "Could not enumerate native shader headers")
    endif()
    string(JSON P2_SHADER_HEADER_COUNT LENGTH "${P2_SHADER_HEADER_JSON}")
    math(EXPR P2_SHADER_HEADER_LAST "${P2_SHADER_HEADER_COUNT} - 1")
    set(P2_SHADER_GENERATED_HEADERS)
    foreach(index RANGE ${P2_SHADER_HEADER_LAST})
        string(JSON header GET "${P2_SHADER_HEADER_JSON}" ${index})
        list(APPEND P2_SHADER_GENERATED_HEADERS "${P2_SHADER_WORK}/${header}")
    endforeach()
    add_custom_command(OUTPUT "${P2_SHADER_WORK}/manifest.json" ${P2_SHADER_GENERATED_HEADERS}
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/prepare_native_shaders.py"
            --perl "${P2_SHADER_PERL}" --output "${P2_SHADER_WORK}"
        DEPENDS ${P2_SHADER_PREP_INPUTS} "${PROJECT_SOURCE_DIR}/tools/prepare_native_shaders.py"
            "${PROJECT_SOURCE_DIR}/tools/shaders/vsh_prep.pl"
        VERBATIM)
    add_custom_target(portal2_shader_headers DEPENDS "${P2_SHADER_WORK}/manifest.json" ${P2_SHADER_GENERATED_HEADERS})
    include("${PROJECT_SOURCE_DIR}/cmake/targets/stdshader_native.cmake")
    add_library(portal2_stdshader_objects OBJECT EXCLUDE_FROM_ALL ${P2_NATIVE_STDSHADER_SOURCES})
    add_dependencies(portal2_stdshader_objects portal2_shader_headers)
    get_target_property(P2_SHADER_INCLUDES portal2_shaderlib_native INCLUDE_DIRECTORIES)
    target_include_directories(portal2_stdshader_objects PRIVATE ${P2_SHADER_INCLUDES}
        "${P2_SHADER_REFERENCE}/materialsystem/stdshaders" "${P2_SHADER_WORK}/fxctmp9_tmp"
        "${P2_SHADER_WORK}/vshtmp9_tmp")
    target_compile_definitions(portal2_stdshader_objects PRIVATE WIN32 _WIN32 COMPILER_MSVC COMPILER_MSVC32
        STDSHADER_DX9_DLL_EXPORT FAST_MATERIALVAR_ACCESS RAD_TELEMETRY_DISABLED USE_ACTUAL_DX
        _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
    target_compile_options(portal2_stdshader_objects PRIVATE /W3 /MP2 /fp:fast /GR /Zc:forScope /arch:SSE)
    target_compile_options(portal2_stdshader_objects PRIVATE "/FI${P2_SHADER_NATIVE_MATERIAL_HEADER}")
    add_library(portal2_game_shader SHARED EXCLUDE_FROM_ALL $<TARGET_OBJECTS:portal2_stdshader_objects>)
    set_target_properties(portal2_game_shader PROPERTIES OUTPUT_NAME game_shader_dx9)
    target_link_libraries(portal2_game_shader PRIVATE portal2_shaderlib_native tier1 interfaces portal2_mathlib
        "${PROJECT_SOURCE_DIR}/src/lib/portal2_native/tier0.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/portal2_native/vstdlib.lib"
        version winmm legacy_stdio_definitions)
    if(BUILD_TESTING)
        add_executable(native_shader_dll_test EXCLUDE_FROM_ALL tools/tests/native_shader_dll_test.cpp)
        target_include_directories(native_shader_dll_test PRIVATE ${P2_SHADER_INCLUDES})
        target_compile_options(native_shader_dll_test PRIVATE "/FI${P2_SHADER_NATIVE_MATERIAL_HEADER}")
        target_compile_definitions(native_shader_dll_test PRIVATE WIN32 _WIN32 COMPILER_MSVC COMPILER_MSVC32
            RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_WARNINGS)
        add_dependencies(native_shader_dll_test portal2_game_shader)
    endif()
endif()
