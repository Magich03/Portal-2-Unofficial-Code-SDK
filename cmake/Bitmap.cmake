# Experimental source library. General resampling, compression and float-image
# APIs are still incomplete; see docs/sdk-modernization.md for verified coverage.
if(PORTAL2_HAVE_REFERENCE)
set(PORTAL2_SHEET_NATIVE_INCLUDE "${CMAKE_CURRENT_BINARY_DIR}/sheet-native-include")
file(MAKE_DIRECTORY "${PORTAL2_SHEET_NATIVE_INCLUDE}/bitmap" "${PORTAL2_SHEET_NATIVE_INCLUDE}/materialsystem")
configure_file(${PORTAL2_REFERENCE_DIR}/public/materialsystem/itexture.h
    "${PORTAL2_SHEET_NATIVE_INCLUDE}/materialsystem/itexture.h" COPYONLY)
foreach(header imaterial.h imaterialvar.h imesh.h meshreader.h)
    configure_file("${PORTAL2_REFERENCE_DIR}/public/materialsystem/${header}"
        "${PORTAL2_SHEET_NATIVE_INCLUDE}/materialsystem/${header}" COPYONLY)
endforeach()
configure_file(${PORTAL2_REFERENCE_DIR}/public/bitmap/psheet.h
    "${PORTAL2_SHEET_NATIVE_INCLUDE}/bitmap/psheet.h" COPYONLY)
# Isolated until particle consumers are migrated to the 512-sample native API.
add_library(portal2_bitmap_sheet_native STATIC EXCLUDE_FROM_ALL src/bitmap/psheet.cpp src/bitmap/psheet_queries.cpp src/bitmap/psheet_material.cpp src/bitmap/psheet_draw.cpp)
target_include_directories(portal2_bitmap_sheet_native BEFORE PUBLIC "${PORTAL2_SHEET_NATIVE_INCLUDE}")
target_include_directories(portal2_bitmap_sheet_native PRIVATE src/public src/public/tier0)
target_compile_definitions(portal2_bitmap_sheet_native PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_compile_features(portal2_bitmap_sheet_native PRIVATE cxx_std_17)
target_link_libraries(portal2_bitmap_sheet_native PRIVATE portal2_mathlib tier1 tier2)
if(MSVC)
    target_compile_options(portal2_bitmap_sheet_native PRIVATE /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING AND MSVC)
    add_executable(bitmap_sheet_draw_test EXCLUDE_FROM_ALL tools/tests/bitmap_sheet_draw_test.cpp)
    target_include_directories(bitmap_sheet_draw_test BEFORE PRIVATE "${PORTAL2_SHEET_NATIVE_INCLUDE}")
    target_include_directories(bitmap_sheet_draw_test PRIVATE src/public src/public/tier0)
    target_compile_definitions(bitmap_sheet_draw_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(bitmap_sheet_draw_test PRIVATE portal2_bitmap_sheet_native
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME bitmap_sheet_draw COMMAND bitmap_sheet_draw_test)
    set_tests_properties(bitmap_sheet_draw PROPERTIES LABELS "bitmap;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(bitmap_sheet_material_test EXCLUDE_FROM_ALL tools/tests/bitmap_sheet_material_test.cpp)
    target_include_directories(bitmap_sheet_material_test BEFORE PRIVATE "${PORTAL2_SHEET_NATIVE_INCLUDE}")
    target_include_directories(bitmap_sheet_material_test PRIVATE src/public src/public/tier0)
    target_compile_definitions(bitmap_sheet_material_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(bitmap_sheet_material_test PRIVATE portal2_bitmap_sheet_native
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME bitmap_sheet_material COMMAND bitmap_sheet_material_test)
    set_tests_properties(bitmap_sheet_material PROPERTIES LABELS "bitmap;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
endif()
endif()

add_library(portal2_bitmap STATIC EXCLUDE_FROM_ALL
    src/bitmap/floatbitmap_buffer.cpp
    src/bitmap/floatbitmap_statistics.cpp
    src/bitmap/floatbitmap_resize.cpp
    src/bitmap/floatbitmap_sampling.cpp
    src/bitmap/floatbitmap_storage.cpp
    src/bitmap/texturepacker.cpp
    src/bitmap/image_block_alpha.cpp
    src/bitmap/image_block_color.cpp
    src/bitmap/image_encode_dxt.cpp
    src/bitmap/image_encode_normal.cpp
    src/bitmap/image_encode_ati.cpp
    src/bitmap/image_resample_rgba.cpp
    src/bitmap/image_resample_accumulate.cpp
    src/bitmap/image_filter_kernel.cpp
    src/bitmap/image_resample_u16.cpp
    src/bitmap/image_resample_float.cpp
    src/bitmap/image_normalize.cpp
    src/bitmap/image_normal_dudv.cpp
    src/bitmap/image_mipmap.cpp
    src/bitmap/bitmap_load.cpp
    src/bitmap/image_psd_resources.cpp
    src/bitmap/image_psd_file.cpp
    src/bitmap/image_psd.cpp
    src/bitmap/image_psd_info.cpp
    src/bitmap/image_tga_file.cpp
    src/bitmap/image_endian.cpp
    src/bitmap/image_tga_rect.cpp
    src/bitmap/image_tga_write_file.cpp
    src/bitmap/image_tga_write.cpp
    src/bitmap/image_tga.cpp
    src/bitmap/image_pfm.cpp
    src/bitmap/bitmap.cpp
    src/bitmap/mipmap_dimensions.cpp
    src/bitmap/imageformat_info.cpp
    src/bitmap/image_memory.cpp
    src/bitmap/image_orientation.cpp
    src/bitmap/image_gamma.cpp
    src/bitmap/image_conversion_rows.cpp
    src/bitmap/image_conversion_packed.cpp
    src/bitmap/image_conversion_float.cpp
    src/bitmap/image_conversion_dispatch.cpp
    src/bitmap/image_conversion_dxt.cpp)
if(WIN32)
    target_sources(portal2_bitmap PRIVATE src/bitmap/image_d3d_formats.cpp)
endif()
target_include_directories(portal2_bitmap PRIVATE src/public src/public/tier0)
target_link_libraries(portal2_bitmap PRIVATE portal2_mathlib tier1)
target_compile_features(portal2_bitmap PRIVATE cxx_std_17)
target_compile_definitions(portal2_bitmap PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
if(MSVC)
    set_source_files_properties(src/bitmap/floatbitmap_buffer.cpp src/bitmap/floatbitmap_sampling.cpp src/bitmap/floatbitmap_statistics.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
    set_source_files_properties(src/bitmap/image_block_color.cpp PROPERTIES COMPILE_OPTIONS "/fp:precise;/arch:SSE2")
    set_source_files_properties(src/bitmap/image_tga_rect.cpp src/bitmap/image_resample_rgba.cpp src/bitmap/image_resample_accumulate.cpp src/bitmap/image_filter_kernel.cpp src/bitmap/image_resample_float.cpp src/bitmap/image_normalize.cpp src/bitmap/image_mipmap.cpp src/bitmap/image_pfm.cpp src/bitmap/image_gamma.cpp src/bitmap/image_conversion_rows.cpp src/bitmap/image_conversion_float.cpp
        PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
endif()

if(BUILD_TESTING)
    if(MSVC)
        foreach(variant native legacy)
            add_library(texture_interface_${variant}_probe OBJECT EXCLUDE_FROM_ALL tools/tests/texture_interface_layout_probe.cpp)
            target_include_directories(texture_interface_${variant}_probe PRIVATE src/public src/public/tier0)
            target_compile_definitions(texture_interface_${variant}_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
            target_compile_options(texture_interface_${variant}_probe PRIVATE /d1reportSingleClassLayoutITexture)
            set_target_properties(texture_interface_${variant}_probe PROPERTIES
                COMPILE_PDB_NAME texture_interface_${variant}_probe
                COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/texture-interface-pdb")
        endforeach()
        target_compile_definitions(texture_interface_native_probe PRIVATE TEXTURE_NATIVE_DECLARATIONS)
    endif()
    add_executable(bitmap_block_alpha_test EXCLUDE_FROM_ALL
        tools/tests/bitmap_block_alpha_test.cpp src/bitmap/image_block_alpha.cpp)
    target_include_directories(bitmap_block_alpha_test PRIVATE src/bitmap)
    target_compile_features(bitmap_block_alpha_test PRIVATE cxx_std_11)
    target_compile_definitions(bitmap_block_alpha_test PRIVATE _CRT_SECURE_NO_WARNINGS)
    add_test(NAME bitmap_block_alpha COMMAND bitmap_block_alpha_test)
    set_tests_properties(bitmap_block_alpha PROPERTIES LABELS "bitmap;compression" TIMEOUT 120)
    # Explicit legacy oracle for characterization before source implementation.
    add_executable(bitmap_resample_rgba_reference_probe EXCLUDE_FROM_ALL
        tools/tests/bitmap_resample_rgba_probe.cpp tools/tests/bitmap_reference_host.cpp)
    target_include_directories(bitmap_resample_rgba_reference_probe PRIVATE src/public src/public/tier0)
    target_compile_definitions(bitmap_resample_rgba_reference_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(bitmap_resample_rgba_reference_probe PRIVATE
        "${PROJECT_SOURCE_DIR}/src/lib/public/bitmap.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier2.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_link_options(bitmap_resample_rgba_reference_probe PRIVATE /NODEFAULTLIB:libc /NODEFAULTLIB:libcd /SAFESEH:NO)
    add_custom_target(bitmap-validation-build)
    add_dependencies(bitmap-validation-build bitmap_block_alpha_test)
    add_executable(bitmap_native_test EXCLUDE_FROM_ALL tools/tests/bitmap_native_test.cpp)
    target_include_directories(bitmap_native_test PRIVATE src/public src/public/tier0)
    target_compile_definitions(bitmap_native_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(bitmap_native_test PRIVATE portal2_bitmap)
    add_test(NAME bitmap_native COMMAND bitmap_native_test)
    set_tests_properties(bitmap_native PROPERTIES LABELS "bitmap;native" TIMEOUT 30)
    add_dependencies(bitmap-validation-build bitmap_native_test)

    # Legacy archives and runtime are confined to explicit test oracles.
    function(portal2_add_bitmap_test name)
        cmake_parse_arguments(TEST "LEGACY_RUNTIME;ROW_DISPATCH;SOURCE_CHECKS" "VALIDATOR" "" ${ARGN})
        foreach(variant candidate reference)
            add_executable(${name}_${variant}_test EXCLUDE_FROM_ALL tools/tests/${name}_test.cpp)
            target_include_directories(${name}_${variant}_test PRIVATE src/public src/public/tier0)
            target_compile_definitions(${name}_${variant}_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
        endforeach()
        target_link_libraries(${name}_candidate_test PRIVATE portal2_bitmap)
        target_link_libraries(${name}_reference_test PRIVATE
            "${PROJECT_SOURCE_DIR}/src/lib/public/bitmap.lib"
            "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
        if(TEST_SOURCE_CHECKS)
            target_compile_definitions(${name}_candidate_test PRIVATE BITMAP_SOURCE_TEST)
        endif()
        if(TEST_ROW_DISPATCH)
            target_sources(${name}_reference_test PRIVATE tools/tests/bitmap_conversion_rows_reference.cpp)
        endif()
        set(runtime_args --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
        if(TEST_LEGACY_RUNTIME)
            target_sources(${name}_reference_test PRIVATE tools/tests/bitmap_reference_host.cpp)
            target_link_libraries(${name}_reference_test PRIVATE
                "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
                "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
                "${PROJECT_SOURCE_DIR}/src/lib/public/tier2.lib"
                "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
            target_link_options(${name}_reference_test PRIVATE /NODEFAULTLIB:libc /NODEFAULTLIB:libcd /SAFESEH:NO)
            list(APPEND runtime_args --reference-runtime-dir "${PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR}")
        endif()
        set(validator compare_math_outputs.py)
        set(validation_labels "bitmap;reference")
        if(TEST_VALIDATOR)
            set(validator "${TEST_VALIDATOR}")
            set(validation_labels "bitmap;independent")
        endif()
        add_test(NAME ${name} COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/${validator}"
            ${name} "$<TARGET_FILE:${name}_candidate_test>" "$<TARGET_FILE:${name}_reference_test>" ${runtime_args})
        set_tests_properties(${name} PROPERTIES LABELS "${validation_labels}" TIMEOUT 120)
        add_dependencies(bitmap-validation-build ${name}_candidate_test ${name}_reference_test)
    endfunction()

    portal2_add_bitmap_test(bitmap_float_buffer LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_float_buffer_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    portal2_add_bitmap_test(bitmap_float_statistics LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_float_statistics_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    # The legacy resize releases its returned pixels. Validate the mathematical
    # contract independently and retain a separate ownership-defect probe.
    portal2_add_bitmap_test(bitmap_float_resize LEGACY_RUNTIME SOURCE_CHECKS VALIDATOR validate_float_resize.py)
    target_link_libraries(bitmap_float_resize_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    portal2_add_bitmap_test(bitmap_float_sampling LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_float_sampling_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    portal2_add_bitmap_test(bitmap_float_storage LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_float_storage_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    if(PORTAL2_HAVE_REFERENCE)
        portal2_add_bitmap_test(bitmap_sheet LEGACY_RUNTIME SOURCE_CHECKS)
        portal2_add_bitmap_test(bitmap_sheet_queries LEGACY_RUNTIME SOURCE_CHECKS)
        target_link_libraries(bitmap_sheet_queries_candidate_test PRIVATE portal2_bitmap_sheet_native tier2 "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
        target_include_directories(bitmap_sheet_queries_candidate_test BEFORE PRIVATE "${PORTAL2_SHEET_NATIVE_INCLUDE}")
        target_link_libraries(bitmap_sheet_candidate_test PRIVATE portal2_bitmap_sheet_native "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
        target_include_directories(bitmap_sheet_candidate_test BEFORE PRIVATE "${PORTAL2_SHEET_NATIVE_INCLUDE}")
    endif()
    portal2_add_bitmap_test(bitmap_texturepacker LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_texturepacker_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
    portal2_add_bitmap_test(bitmap_d3d_formats LEGACY_RUNTIME SOURCE_CHECKS)
    target_sources(bitmap_d3d_formats_reference_test PRIVATE tools/tests/bitmap_unused_xg_host.cpp)
    portal2_add_bitmap_test(bitmap_endian LEGACY_RUNTIME)
    target_sources(bitmap_endian_reference_test PRIVATE tools/tests/bitmap_endian_reference_host.cpp)
    portal2_add_bitmap_test(bitmap_mipmap LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_normal_dudv LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_normalize LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_normalize_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
    portal2_add_bitmap_test(bitmap_height_normal LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_resample_float LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_resample_u16 LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_filter_kernel LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_accumulate LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_alpha_coverage LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_resample_rgba LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_height_normal_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
    portal2_add_bitmap_test(bitmap_mips)
    portal2_add_bitmap_test(bitmap_formats SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_memory)
    portal2_add_bitmap_test(bitmap_orientation LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_flips LEGACY_RUNTIME SOURCE_CHECKS)
    portal2_add_bitmap_test(bitmap_gamma LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_conversion_rows LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_special_rows LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_packed_rows LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_float_rows LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_half_decode LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_half_encode LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_hdr_integer LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_hdr_encode LEGACY_RUNTIME ROW_DISPATCH)
    portal2_add_bitmap_test(bitmap_dispatch LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_dxt1 LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_dxt5 LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_ati LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_compressed_contract LEGACY_RUNTIME)
    portal2_add_bitmap_test(bitmap_pfm LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_pfm_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_pfm_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_pfm_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_load LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_load_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_load_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_load_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_psd_resources LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_psd_resources_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_psd_resources_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_psd_resources_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_psd LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_psd_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_psd_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_psd_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_psd_file LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_psd_file_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_psd_file_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_psd_file_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_psd_info LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_psd_info_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_psd_info_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_psd_info_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_feather LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_feather_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_feather_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_feather_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_rect LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_rect_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_rect_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_rect_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_write_file LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_write_file_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_write_file_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_write_file_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_file LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_file_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_file_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_file_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_load LEGACY_RUNTIME SOURCE_CHECKS)
    target_link_libraries(bitmap_tga_load_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_load_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_load_reference_test PRIVATE src/public/tier0/memoverride.cpp)
    portal2_add_bitmap_test(bitmap_tga_write LEGACY_RUNTIME)
    target_link_libraries(bitmap_tga_write_candidate_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" portal2_tier1_buffer "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_sources(bitmap_tga_write_candidate_test PRIVATE src/public/tier0/memoverride.cpp)
    target_sources(bitmap_tga_write_reference_test PRIVATE src/public/tier0/memoverride.cpp)
endif()
