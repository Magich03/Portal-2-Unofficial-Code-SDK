# Explicit reference tests only; the legacy oracle is never linked into SDK outputs.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_executable(expression_candidate_probe EXCLUDE_FROM_ALL tools/tests/expression_reference_probe.cpp)
target_include_directories(expression_candidate_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(expression_candidate_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(expression_candidate_probe PRIVATE portal2_mathlib tier1
    "${PROJECT_SOURCE_DIR}/src/lib/portal2_native/tier0.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/portal2_native/vstdlib.lib")
add_executable(expression_reference_probe EXCLUDE_FROM_ALL tools/tests/expression_reference_probe.cpp)
target_include_directories(expression_reference_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(expression_reference_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(expression_reference_probe PRIVATE
    "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
add_executable(buoyancy_simd_probe EXCLUDE_FROM_ALL tools/tests/buoyancy_simd_probe.cpp)
target_include_directories(buoyancy_simd_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(buoyancy_simd_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32)
target_link_libraries(buoyancy_simd_probe PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
set(PORTAL2_TEST_RUNTIME_DIR "" CACHE PATH "Portal 2 bin directory containing tier0.dll for reference tests")
set(PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR "" CACHE PATH "Compatible 32-bit SDK runtime for the expression archive oracle only")
add_custom_target(expression-validation-build DEPENDS expression_candidate_probe expression_reference_probe)
if(PORTAL2_TEST_RUNTIME_DIR AND PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR)
    add_test(NAME mathlib_expression
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_expression_outputs.py"
            --candidate "$<TARGET_FILE:expression_candidate_probe>"
            --reference "$<TARGET_FILE:expression_reference_probe>"
            --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}"
            --reference-runtime-dir "${PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR}")
    set_tests_properties(mathlib_expression PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
endif()
set(math_cases plane_transform polygon_decompose polygon_intersection line_intersection polygon_containment polygon_qem polygon_simplify polyhedron_rounding polyhedron convex_bounds simplex box_buoyancy_simd box_buoyancy polygon eigen simd_matrix_soa orientation sparse_noise vector_transform frustum_generate geometry_measure
    planefit kdop cholesky noise camera math_transitive geometry lightdesc fast_trig)
set(math_test_targets)
foreach(case IN LISTS math_cases)
    foreach(variant candidate reference)
        set(target "${case}_${variant}_test")
        add_executable(${target} EXCLUDE_FROM_ALL "tools/tests/${case}_test.cpp")
        target_include_directories(${target} PRIVATE src/public src/public/tier0)
        target_compile_definitions(${target} PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
        if(case STREQUAL "fast_trig")
            target_compile_options(${target} PRIVATE /fp:strict)
        endif()
        if(case STREQUAL "simd_matrix_soa")
            # Test fixture allocation only; the new math method uses inline container accessors.
            target_sources(${target} PRIVATE src/public/tier0/memoverride.cpp)
            target_link_libraries(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
                "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib")
        endif()
        if(variant STREQUAL "candidate")
            target_link_libraries(${target} PRIVATE portal2_mathlib)
            if(case STREQUAL "polygon_decompose" OR case STREQUAL "polygon_intersection" OR case STREQUAL "polygon_containment" OR case STREQUAL "polygon_qem" OR case STREQUAL "polyhedron" OR case STREQUAL "polygon" OR case STREQUAL "polygon_simplify")
                # CUtlVector's external memmove boundary; actual memory copy only.
                target_sources(${target} PRIVATE tools/tests/legacy_memory_test_support.cpp)
            endif()
            if(case STREQUAL "plane_transform" OR case STREQUAL "sparse_noise" OR case STREQUAL "polygon_intersection")
                target_compile_definitions(${target} PRIVATE TEST_SOURCE_BOUNDARIES)
            endif()
        else()
            if(case STREQUAL "simplex")
                target_compile_definitions(${target} PRIVATE SIMPLEX_REFERENCE_STORAGE)
            endif()
            target_link_libraries(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib")
            if(case STREQUAL "polygon_decompose" OR case STREQUAL "polygon_intersection" OR case STREQUAL "polygon_containment" OR case STREQUAL "polygon_qem" OR case STREQUAL "polygon_simplify" OR case STREQUAL "polygon" OR case STREQUAL "convex_bounds" OR case STREQUAL "polyhedron" OR case STREQUAL "polyhedron_rounding")
                # Legacy polygon.obj includes unrelated CUtlVector helpers.
                target_sources(${target} PRIVATE tools/tests/legacy_memory_test_support.cpp)
            endif()
        endif()
        if(NOT (case STREQUAL "fast_trig" AND variant STREQUAL "candidate"))
            target_link_libraries(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
        endif()
        list(APPEND math_test_targets ${target})
    endforeach()
    add_test(NAME "mathlib_${case}"
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
            "${case}" "$<TARGET_FILE:${case}_candidate_test>" "$<TARGET_FILE:${case}_reference_test>"
            --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
    set_tests_properties("mathlib_${case}" PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
endforeach()

# Keep the existing target name for callers of the original packet-layout test.
add_executable(convex_bounds_algorithm_test EXCLUDE_FROM_ALL tools/tests/convex_bounds_test.cpp src/mathlib/convex_bounds.cpp)
target_include_directories(convex_bounds_algorithm_test PRIVATE src/public src/public/tier0)
target_compile_definitions(convex_bounds_algorithm_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(convex_bounds_algorithm_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
add_test(NAME mathlib_convex_bounds_algorithm COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py" convex_bounds_algorithm
    "$<TARGET_FILE:convex_bounds_algorithm_test>" "$<TARGET_FILE:convex_bounds_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
set_tests_properties(mathlib_convex_bounds_algorithm PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
list(APPEND math_test_targets convex_bounds_algorithm_test)

add_executable(eigen_algorithm_test EXCLUDE_FROM_ALL tools/tests/eigen_test.cpp src/mathlib/eigen.cpp)
target_include_directories(eigen_algorithm_test PRIVATE src/public src/public/tier0)
target_compile_definitions(eigen_algorithm_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
# Isolate the diagonalizer's algorithm from differences in the source quaternion primitives.
target_link_libraries(eigen_algorithm_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
add_test(NAME mathlib_eigen_algorithm COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py" eigen_algorithm
    "$<TARGET_FILE:eigen_algorithm_test>" "$<TARGET_FILE:eigen_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
set_tests_properties(mathlib_eigen_algorithm PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
list(APPEND math_test_targets eigen_algorithm_test)

add_executable(frustum_test EXCLUDE_FROM_ALL tools/tests/frustum_test.cpp)
add_executable(frustum_reference_test EXCLUDE_FROM_ALL tools/tests/frustum_test.cpp)
foreach(target frustum_test frustum_reference_test)
    target_include_directories(${target} PRIVATE src/public src/public/tier0)
    target_compile_definitions(${target} PRIVATE COMPILER_MSVC COMPILER_MSVC32)
endforeach()
target_link_libraries(frustum_test PRIVATE portal2_mathlib)
target_link_libraries(frustum_reference_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
add_test(NAME mathlib_frustum COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py" frustum
    "$<TARGET_FILE:frustum_test>" "$<TARGET_FILE:frustum_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
set_tests_properties(mathlib_frustum PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
add_custom_target(mathlib-validation-build DEPENDS ${math_test_targets} frustum_test frustum_reference_test)

# Separate algorithm comparison from source primitive rounding differences.
add_executable(polygon_qem_algorithm_test EXCLUDE_FROM_ALL tools/tests/polygon_qem_test.cpp
    src/mathlib/polygon_qem.cpp tools/tests/legacy_memory_test_support.cpp)
target_include_directories(polygon_qem_algorithm_test PRIVATE src/public src/public/tier0)
target_compile_definitions(polygon_qem_algorithm_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(polygon_qem_algorithm_test PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
add_test(NAME mathlib_polygon_qem_algorithm COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py" polygon_qem_algorithm
    "$<TARGET_FILE:polygon_qem_algorithm_test>" "$<TARGET_FILE:polygon_qem_reference_test>"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}")
set_tests_properties(mathlib_polygon_qem_algorithm PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
add_dependencies(mathlib-validation-build polygon_qem_algorithm_test)

add_executable(polygon_decompose_reference_probe EXCLUDE_FROM_ALL tools/tests/polygon_decompose_probe.cpp
    tools/tests/legacy_memory_test_support.cpp)
target_include_directories(polygon_decompose_reference_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(polygon_decompose_reference_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(polygon_decompose_reference_probe PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")

# Validate the source driver with the reference step until the native step is complete.
add_executable(polygon_decompose_driver_probe EXCLUDE_FROM_ALL tools/tests/polygon_decompose_probe.cpp
    src/mathlib/polygon_decompose.cpp tools/tests/legacy_memory_test_support.cpp)
target_include_directories(polygon_decompose_driver_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(polygon_decompose_driver_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS
    DecomposePolygon=SourceDecomposePolygon)
target_link_libraries(polygon_decompose_driver_probe PRIVATE "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
    "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")

target_sources(polygon_containment_reference_test PRIVATE tools/tests/polygon_containment_reference.cpp)
add_dependencies(polygon_containment_reference_test polygon_decompose_reference_probe)

add_test(NAME mathlib_polygon_decompose_driver COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/run_polygon_decompose_reference.py"
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --candidate "$<TARGET_FILE:polygon_decompose_driver_probe>")
set_tests_properties(mathlib_polygon_decompose_driver PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
add_dependencies(mathlib-validation-build polygon_decompose_driver_probe polygon_decompose_reference_probe)

target_sources(polygon_intersection_reference_test PRIVATE tools/tests/polygon_containment_reference.cpp)
add_dependencies(polygon_intersection_reference_test polygon_decompose_reference_probe)

add_executable(polygon_decompose_candidate_probe EXCLUDE_FROM_ALL tools/tests/polygon_decompose_probe.cpp
    tools/tests/legacy_memory_test_support.cpp)
target_include_directories(polygon_decompose_candidate_probe PRIVATE src/public src/public/tier0)
target_compile_definitions(polygon_decompose_candidate_probe PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(polygon_decompose_candidate_probe PRIVATE portal2_mathlib "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib")
add_test(NAME mathlib_polygon_decompose_fixtures COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/tests/run_polygon_decompose_reference.py" --native
    --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --candidate "$<TARGET_FILE:polygon_decompose_candidate_probe>")
set_tests_properties(mathlib_polygon_decompose_fixtures PROPERTIES LABELS "mathlib;reference" TIMEOUT 120)
add_dependencies(mathlib-validation-build polygon_decompose_candidate_probe)
