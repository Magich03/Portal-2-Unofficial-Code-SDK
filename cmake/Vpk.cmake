# Standalone candidate; validate the public API before linking game consumers.
add_library(portal2_vpklib STATIC EXCLUDE_FROM_ALL src/vpklib/packedstore.cpp)
target_include_directories(portal2_vpklib PRIVATE
    src/public src/public/tier0 src/public/tier1 src/common)
target_compile_definitions(portal2_vpklib PRIVATE
    WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32 PORTAL2_NATIVE
    RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_WARNINGS)
target_compile_options(portal2_vpklib PRIVATE /W3 /GR /Zc:forScope)
set_target_properties(portal2_vpklib PROPERTIES FOLDER "SDK candidates")

# This is the native Portal 2 declaration. The older candidate above has a
# different object layout and must not be mixed with consumers of this header.
add_library(portal2_vpk_native_headers INTERFACE)
target_include_directories(portal2_vpk_native_headers INTERFACE
    "${PROJECT_SOURCE_DIR}/src/vpklib/include")
add_library(portal2_vpk_native STATIC EXCLUDE_FROM_ALL src/vpklib/packedstore_native.cpp)
target_include_directories(portal2_vpk_native BEFORE PRIVATE src/vpklib/include)
target_include_directories(portal2_vpk_native PRIVATE src/public src/public/tier0 src/public/tier1)
target_link_libraries(portal2_vpk_native PUBLIC portal2_vpk_native_headers)
target_compile_definitions(portal2_vpk_native PRIVATE WIN32 _WIN32 COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_compile_options(portal2_vpk_native PRIVATE /Gy /W3)
set_target_properties(portal2_vpk_native PROPERTIES FOLDER "SDK candidates")
if(BUILD_TESTING)
    add_library(vpk_native_layout STATIC EXCLUDE_FROM_ALL tools/tests/vpk_native_layout.cpp)
    target_link_libraries(vpk_native_layout PRIVATE portal2_vpk_native_headers)
    target_include_directories(vpk_native_layout BEFORE PRIVATE src/vpklib/include)
    target_include_directories(vpk_native_layout PRIVATE src/public src/public/tier0 src/public/tier1)
    target_compile_definitions(vpk_native_layout PRIVATE WIN32 _WIN32 COMPILER_MSVC COMPILER_MSVC32)
    set_target_properties(vpk_native_layout PROPERTIES FOLDER "Validation")

    add_executable(vpk_reference_probe EXCLUDE_FROM_ALL tools/tests/vpk_reference_probe.cpp
        src/public/tier0/memoverride.cpp)
    target_include_directories(vpk_reference_probe BEFORE PRIVATE src/vpklib/include)
    target_include_directories(vpk_reference_probe PRIVATE src/public src/public/tier0 src/public/tier1)
    target_compile_definitions(vpk_reference_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(vpk_reference_probe PRIVATE
        "${PROJECT_SOURCE_DIR}/src/lib/public/vpklib.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_link_options(vpk_reference_probe PRIVATE /OPT:REF /OPT:ICF)
    set_target_properties(vpk_reference_probe PROPERTIES FOLDER "Validation")
    add_executable(vpk_native_probe EXCLUDE_FROM_ALL tools/tests/vpk_reference_probe.cpp
        src/public/tier0/memoverride.cpp)
    target_include_directories(vpk_native_probe BEFORE PRIVATE src/vpklib/include)
    target_include_directories(vpk_native_probe PRIVATE src/public src/public/tier0 src/public/tier1)
    target_compile_definitions(vpk_native_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(vpk_native_probe PRIVATE portal2_vpk_native tier1
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib")
    target_link_options(vpk_native_probe PRIVATE /OPT:REF /OPT:ICF /NODEFAULTLIB:vpklib.lib)
    set_target_properties(vpk_native_probe PROPERTIES FOLDER "Validation")
endif()
