foreach(case tier1_symbol tier1_memstack tier1_mempool tier1_bitbuf tier1_buffer tier1_strings tier1_utlstring tier1_checksum)
foreach(variant candidate reference)
    add_executable(${case}_${variant}_test EXCLUDE_FROM_ALL tools/tests/${case}_test.cpp src/public/tier0/memoverride.cpp)
    target_include_directories(${case}_${variant}_test PRIVATE src/public src/public/tier0)
    target_compile_definitions(${case}_${variant}_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_options(${case}_${variant}_test PRIVATE /OPT:REF /OPT:ICF /MAP)
    if(variant STREQUAL "candidate")
        target_compile_definitions(${case}_${variant}_test PRIVATE PORTAL2_SOURCE_CANDIDATE)
        target_link_libraries(${case}_${variant}_test PRIVATE portal2_tier1_buffer)
    endif()
    if(variant STREQUAL "reference")
        target_link_libraries(${case}_${variant}_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib")
    endif()
    target_link_libraries(${case}_${variant}_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
endforeach()
endforeach()
add_custom_target(tier1-buffer-validation-build DEPENDS tier1_symbol_candidate_test tier1_symbol_reference_test tier1_memstack_candidate_test tier1_memstack_reference_test tier1_mempool_candidate_test tier1_mempool_reference_test tier1_bitbuf_candidate_test tier1_bitbuf_reference_test tier1_buffer_candidate_test tier1_buffer_reference_test tier1_strings_candidate_test tier1_strings_reference_test tier1_utlstring_candidate_test tier1_utlstring_reference_test tier1_checksum_candidate_test tier1_checksum_reference_test)
add_test(NAME tier1_buffer COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    tier1_buffer "$<TARGET_FILE:tier1_buffer_candidate_test>" "$<TARGET_FILE:tier1_buffer_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_buffer PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_strings COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    tier1_strings "$<TARGET_FILE:tier1_strings_candidate_test>" "$<TARGET_FILE:tier1_strings_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_strings PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_utlstring COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    tier1_utlstring "$<TARGET_FILE:tier1_utlstring_candidate_test>" "$<TARGET_FILE:tier1_utlstring_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_utlstring PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_checksum COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    tier1_checksum "$<TARGET_FILE:tier1_checksum_candidate_test>" "$<TARGET_FILE:tier1_checksum_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_checksum PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_bitbuf COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
 tier1_bitbuf "$<TARGET_FILE:tier1_bitbuf_candidate_test>" "$<TARGET_FILE:tier1_bitbuf_reference_test>"
 --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_bitbuf PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_mempool COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
 tier1_mempool "$<TARGET_FILE:tier1_mempool_candidate_test>" "$<TARGET_FILE:tier1_mempool_reference_test>"
 --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_mempool PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_memstack COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
 tier1_memstack "$<TARGET_FILE:tier1_memstack_candidate_test>" "$<TARGET_FILE:tier1_memstack_reference_test>"
 --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_memstack PROPERTIES LABELS "tier1;reference" TIMEOUT 120)

add_test(NAME tier1_symbol COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
 tier1_symbol "$<TARGET_FILE:tier1_symbol_candidate_test>" "$<TARGET_FILE:tier1_symbol_reference_test>"
 --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(tier1_symbol PROPERTIES LABELS "tier1;reference" TIMEOUT 120)
