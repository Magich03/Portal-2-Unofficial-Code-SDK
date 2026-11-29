set(PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR "" CACHE PATH "Matching historical tier0 runtime for the raytrace oracle only")
foreach(case raytrace raytrace_vertices raytrace_size raytrace_serialize raytrace_stream)
foreach(variant candidate reference)
    add_executable(${case}_${variant}_test EXCLUDE_FROM_ALL tools/tests/${case}_test.cpp
        src/public/tier0/memoverride.cpp)
    target_include_directories(${case}_${variant}_test PRIVATE src/public src/public/tier0)
    target_compile_definitions(${case}_${variant}_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_options(${case}_${variant}_test PRIVATE /OPT:REF /OPT:ICF)
    if(variant STREQUAL "candidate")
        if(NOT case STREQUAL "raytrace_serialize")
            target_sources(${case}_${variant}_test PRIVATE tools/tests/legacy_memory_test_support.cpp)
        endif()
        target_link_libraries(${case}_${variant}_test PRIVATE portal2_raytrace portal2_mathlib)
    else()
        target_link_libraries(${case}_${variant}_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/raytrace.lib"
            "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
            "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    endif()
    if(case STREQUAL "raytrace_serialize")
        if(variant STREQUAL "candidate")
            target_link_libraries(${case}_${variant}_test PRIVATE portal2_tier1_buffer)
            target_link_options(${case}_${variant}_test PRIVATE /MAP)
        endif()
        target_link_libraries(${case}_${variant}_test PRIVATE
            "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    endif()
    target_link_libraries(${case}_${variant}_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
endforeach()
endforeach()
add_custom_target(raytrace-validation-build DEPENDS raytrace_candidate_test raytrace_reference_test raytrace_vertices_candidate_test raytrace_vertices_reference_test raytrace_size_candidate_test raytrace_size_reference_test raytrace_serialize_candidate_test raytrace_serialize_reference_test raytrace_stream_candidate_test raytrace_stream_reference_test)
add_test(NAME raytrace_core COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    raytrace "$<TARGET_FILE:raytrace_candidate_test>" "$<TARGET_FILE:raytrace_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(raytrace_core PROPERTIES LABELS "raytrace;reference" TIMEOUT 120)

add_test(NAME raytrace_vertices COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    raytrace_vertices "$<TARGET_FILE:raytrace_vertices_candidate_test>" "$<TARGET_FILE:raytrace_vertices_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(raytrace_vertices PROPERTIES LABELS "raytrace;reference" TIMEOUT 120)

add_test(NAME raytrace_size COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    raytrace_size "$<TARGET_FILE:raytrace_size_candidate_test>" "$<TARGET_FILE:raytrace_size_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(raytrace_size PROPERTIES LABELS "raytrace;reference" TIMEOUT 120)

add_test(NAME raytrace_serialize COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    raytrace_serialize "$<TARGET_FILE:raytrace_serialize_candidate_test>" "$<TARGET_FILE:raytrace_serialize_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(raytrace_serialize PROPERTIES LABELS "raytrace;reference" TIMEOUT 120)

add_test(NAME raytrace_stream COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
    raytrace_stream "$<TARGET_FILE:raytrace_stream_candidate_test>" "$<TARGET_FILE:raytrace_stream_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
    --reference-runtime-dir "${PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR}")
set_tests_properties(raytrace_stream PROPERTIES LABELS "raytrace;reference" TIMEOUT 120)
