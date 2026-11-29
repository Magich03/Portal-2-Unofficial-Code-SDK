# Native particle declarations remain isolated while legacy callers still link
# particles.lib. Do not replace production headers without migrating callers.
set(PORTAL2_PARTICLE_NATIVE_INCLUDE "${CMAKE_CURRENT_BINARY_DIR}/particle-native-include")
file(MAKE_DIRECTORY "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/tier1")
configure_file(${PORTAL2_REFERENCE_DIR}/public/tier1/utlstringmap.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/tier1/utlstringmap.h" COPYONLY)
file(MAKE_DIRECTORY "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/bitmap" "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/particles" "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/materialsystem")
foreach(header imaterial.h imaterialvar.h itexture.h)
    configure_file("${PORTAL2_REFERENCE_DIR}/public/materialsystem/${header}"
        "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/materialsystem/${header}" COPYONLY)
endforeach()
configure_file(src/public/native/materialsystem/imaterialsystem.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/materialsystem/imaterialsystem.h" COPYONLY)
configure_file(${PORTAL2_REFERENCE_DIR}/public/particles/particles.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/particles/particles.h" COPYONLY)
configure_file(${PORTAL2_REFERENCE_DIR}/public/materialsystem/imesh.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/materialsystem/imesh.h" COPYONLY)
configure_file(${PORTAL2_REFERENCE_DIR}/public/materialsystem/meshreader.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/materialsystem/meshreader.h" COPYONLY)
configure_file(${PORTAL2_REFERENCE_DIR}/public/bitmap/psheet.h
    "${PORTAL2_PARTICLE_NATIVE_INCLUDE}/bitmap/psheet.h" COPYONLY)
add_library(portal2_particles_snapshot STATIC EXCLUDE_FROM_ALL src/particles/particle_snapshot.cpp src/particles/particle_snapshot_serialization.cpp)
add_library(portal2_renderutils_native STATIC EXCLUDE_FROM_ALL src/tier2/renderutils.cpp src/tier2/meshutils.cpp src/tier2/beamsegdraw.cpp)
target_include_directories(portal2_renderutils_native BEFORE PRIVATE "${PORTAL2_PARTICLE_NATIVE_INCLUDE}")
target_include_directories(portal2_renderutils_native PRIVATE src/public src/public/tier0 src/public/tier1 src/public/tier2)
target_compile_features(portal2_renderutils_native PRIVATE cxx_std_17)
target_compile_definitions(portal2_renderutils_native PRIVATE COMPILER_MSVC COMPILER_MSVC32 PORTAL2_NATIVE RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_WARNINGS)
target_link_libraries(portal2_renderutils_native PRIVATE tier1 portal2_mathlib interfaces)
target_include_directories(portal2_particles_snapshot BEFORE PUBLIC "${PORTAL2_PARTICLE_NATIVE_INCLUDE}" src/public)
target_include_directories(portal2_particles_snapshot PUBLIC src/public/tier0 src/public/tier1)
target_compile_features(portal2_particles_snapshot PUBLIC cxx_std_17)
target_compile_definitions(portal2_particles_snapshot PUBLIC COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(portal2_particles_snapshot PRIVATE tier1 portal2_mathlib portal2_dmx)
add_library(portal2_particles_core STATIC EXCLUDE_FROM_ALL src/particles/particle_attributes.cpp src/particles/particle_operator.cpp src/particles/particle_collection.cpp src/particles/particle_collection_cache.cpp src/particles/particle_random.cpp src/particles/particle_material.cpp src/particles/particle_initialization.cpp src/particles/particle_selection.cpp src/particles/particle_manager_state.cpp src/particles/particle_dictionary.cpp src/particles/particle_sheets.cpp src/particles/particle_manager_lifecycle.cpp src/particles/particle_definition_schema.cpp src/particles/particle_operator_parsing.cpp src/particles/particle_definition_read.cpp src/particles/particle_decay_operators.cpp src/particles/particle_random_initializers.cpp src/particles/particle_sequence_initializers.cpp src/particles/particle_rotation_operators.cpp src/particles/particle_burst_emitter.cpp src/particles/particle_maintain_emitter.cpp src/particles/particle_continuous_emitter.cpp src/particles/particle_noise_emitter.cpp src/particles/particle_movement_operator.cpp src/particles/particle_force_generators.cpp src/particles/particle_constraints.cpp src/particles/particle_paths.cpp src/particles/particle_world_collision.cpp src/particles/particle_position_initializers.cpp src/particles/particle_fade_operators.cpp src/particles/particle_clamp_operators.cpp src/particles/particle_vector_operators.cpp src/particles/particle_remap_operators.cpp src/particles/particle_velocity_operators.cpp src/particles/particle_cull_operators.cpp src/particles/particle_projected_renderer.cpp src/particles/particle_render_data.cpp src/particles/particle_screen_velocity_renderer.cpp src/particles/particle_model_renderer.cpp src/particles/particle_blob_renderer.cpp src/particles/particle_rope_data.cpp src/particles/particle_rope_renderer.cpp src/particles/particle_trail_renderer.cpp src/particles/particle_sprite_renderer.cpp)
target_include_directories(portal2_particles_core PRIVATE src/common)
target_link_libraries(portal2_particles_core PUBLIC portal2_particles_snapshot PRIVATE portal2_bitmap_sheet_native portal2_renderutils_native interfaces)
if(BUILD_TESTING AND MSVC)
    add_executable(renderutils_native_test EXCLUDE_FROM_ALL tools/tests/renderutils_native_test.cpp)
    target_include_directories(renderutils_native_test BEFORE PRIVATE "${PORTAL2_PARTICLE_NATIVE_INCLUDE}")
    target_include_directories(renderutils_native_test PRIVATE src/public src/public/tier0 src/public/tier1)
    target_compile_definitions(renderutils_native_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(renderutils_native_test PRIVATE portal2_renderutils_native
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME renderutils_native COMMAND renderutils_native_test)
    set_tests_properties(renderutils_native PROPERTIES LABELS "render;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_operator_parsing_test EXCLUDE_FROM_ALL tools/tests/particle_operator_parsing_test.cpp)
    target_include_directories(particle_operator_parsing_test PRIVATE src/particles)
    target_link_libraries(particle_operator_parsing_test PRIVATE portal2_particles_core portal2_renderutils_native tier2
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_operator_parsing COMMAND particle_operator_parsing_test)
    set_tests_properties(particle_operator_parsing PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_initialization_test EXCLUDE_FROM_ALL tools/tests/particle_initialization_test.cpp)
    target_include_directories(particle_initialization_test PRIVATE src/particles src/common)
    target_link_libraries(particle_initialization_test PRIVATE portal2_particles_core portal2_renderutils_native tier2
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    target_link_options(particle_initialization_test PRIVATE "/MAP:${CMAKE_CURRENT_BINARY_DIR}/particle_initialization.map")
    add_test(NAME particle_initialization COMMAND particle_initialization_test)
    set_tests_properties(particle_initialization PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_material_test EXCLUDE_FROM_ALL tools/tests/particle_material_test.cpp)
    target_link_libraries(particle_material_test PRIVATE portal2_particles_core portal2_renderutils_native tier2
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_material COMMAND particle_material_test)
    set_tests_properties(particle_material PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_timing_test EXCLUDE_FROM_ALL tools/tests/particle_timing_test.cpp)
    target_link_libraries(particle_timing_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_timing COMMAND particle_timing_test)
    set_tests_properties(particle_timing PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_random_test EXCLUDE_FROM_ALL tools/tests/particle_random_test.cpp)
    target_link_libraries(particle_random_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_random COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/run_particle_random.py"
        "$<TARGET_FILE:particle_random_test>" "${PORTAL2_TEST_RUNTIME_DIR}")
    set_tests_properties(particle_random PROPERTIES LABELS "particles;native;reference" TIMEOUT 60)
    add_executable(particle_initializers_test EXCLUDE_FROM_ALL tools/tests/particle_initializers_test.cpp)
    target_link_libraries(particle_initializers_test PRIVATE portal2_particles_core portal2_renderutils_native tier2
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_initializers COMMAND particle_initializers_test)
    set_tests_properties(particle_initializers PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_storage_test EXCLUDE_FROM_ALL tools/tests/particle_storage_test.cpp)
    target_link_libraries(particle_storage_test PRIVATE portal2_particles_core portal2_renderutils_native tier2
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_storage COMMAND particle_storage_test)
    set_tests_properties(particle_storage PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_control_points_test EXCLUDE_FROM_ALL tools/tests/particle_control_points_test.cpp)
    target_link_libraries(particle_control_points_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_control_points COMMAND particle_control_points_test)
    set_tests_properties(particle_control_points PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_history_test EXCLUDE_FROM_ALL tools/tests/particle_history_test.cpp)
    target_link_libraries(particle_history_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_history COMMAND particle_history_test)
    set_tests_properties(particle_history PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_collection_test EXCLUDE_FROM_ALL tools/tests/particle_collection_test.cpp)
    target_link_libraries(particle_collection_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_collection COMMAND particle_collection_test)
    set_tests_properties(particle_collection PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    foreach(variant candidate reference)
        add_executable(particle_operator_fastpath_${variant}_test EXCLUDE_FROM_ALL tools/tests/particle_operator_fastpath_test.cpp)
        target_include_directories(particle_operator_fastpath_${variant}_test PRIVATE src/public src/public/tier0)
        target_compile_definitions(particle_operator_fastpath_${variant}_test PRIVATE COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
        target_link_libraries(particle_operator_fastpath_${variant}_test PRIVATE
            "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    endforeach()
    target_include_directories(particle_operator_fastpath_candidate_test BEFORE PRIVATE "${PORTAL2_PARTICLE_NATIVE_INCLUDE}")
    target_link_libraries(particle_operator_fastpath_candidate_test PRIVATE portal2_particles_core)
    target_link_libraries(particle_operator_fastpath_reference_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/lib/public/particles.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/tier1.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier2.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/mathlib.lib"
        "${PROJECT_SOURCE_DIR}/src/lib/public/dmxloader.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/interfaces.lib")
    target_sources(particle_operator_fastpath_reference_test PRIVATE tools/tests/dmx_reference_assert_host.cpp)
    target_link_options(particle_operator_fastpath_reference_test PRIVATE /NODEFAULTLIB:libc /NODEFAULTLIB:libcd /SAFESEH:NO)
    add_test(NAME particle_operator_fastpath COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tests/compare_math_outputs.py"
        particle_operator_fastpath "$<TARGET_FILE:particle_operator_fastpath_candidate_test>" "$<TARGET_FILE:particle_operator_fastpath_reference_test>"
        --runtime-dir "${PORTAL2_TEST_RUNTIME_DIR}" --reference-runtime-dir "${PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR}")
    set_tests_properties(particle_operator_fastpath PROPERTIES LABELS "particles;reference" TIMEOUT 120)
    add_executable(particle_operator_test EXCLUDE_FROM_ALL tools/tests/particle_operator_test.cpp)
    target_link_libraries(particle_operator_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_operator COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/tests/run_particle_operator.py"
        "$<TARGET_FILE:particle_operator_test>" "${PORTAL2_TEST_RUNTIME_DIR}")
    set_tests_properties(particle_operator PROPERTIES LABELS "particles;native;reference" TIMEOUT 120)
    add_executable(particle_attributes_test EXCLUDE_FROM_ALL tools/tests/particle_attributes_test.cpp)
    target_link_libraries(particle_attributes_test PRIVATE portal2_particles_core
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_attributes COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/tests/run_particle_attributes.py"
        "$<TARGET_FILE:particle_attributes_test>" "${PORTAL2_TEST_RUNTIME_DIR}")
    set_tests_properties(particle_attributes PROPERTIES LABELS "particles;native;reference" TIMEOUT 120)
    add_executable(particle_snapshot_file_test EXCLUDE_FROM_ALL tools/tests/particle_snapshot_file_test.cpp)
    target_link_libraries(particle_snapshot_file_test PRIVATE portal2_particles_snapshot
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_snapshot_file COMMAND particle_snapshot_file_test)
    set_tests_properties(particle_snapshot_file PROPERTIES LABELS "particles;native;dmx" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    add_executable(particle_snapshot_test EXCLUDE_FROM_ALL tools/tests/particle_snapshot_test.cpp)
    target_link_libraries(particle_snapshot_test PRIVATE portal2_particles_snapshot
        "${PROJECT_SOURCE_DIR}/src/lib/public/tier0.lib" "${PROJECT_SOURCE_DIR}/src/lib/public/vstdlib.lib" legacy_stdio_definitions)
    add_test(NAME particle_snapshot COMMAND particle_snapshot_test)
    set_tests_properties(particle_snapshot PROPERTIES LABELS "particles;native" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${PORTAL2_TEST_RUNTIME_DIR}")
    foreach(variant native legacy)
        add_library(particle_interface_${variant}_probe OBJECT EXCLUDE_FROM_ALL
            tools/tests/particle_interface_layout_probe.cpp)
        target_include_directories(particle_interface_${variant}_probe PRIVATE src/public src/public/tier0)
        target_compile_definitions(particle_interface_${variant}_probe PRIVATE
            COMPILER_MSVC COMPILER_MSVC32 _CRT_SECURE_NO_WARNINGS)
        target_compile_options(particle_interface_${variant}_probe PRIVATE
            /d1reportSingleClassLayoutIParticleSystemQuery)
        set_target_properties(particle_interface_${variant}_probe PROPERTIES
            COMPILE_PDB_NAME particle_interface_${variant}_probe
            COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/particle-interface-pdb")
    endforeach()
    target_compile_definitions(particle_interface_native_probe PRIVATE PARTICLE_NATIVE_DECLARATIONS)
endif()

# Preserve native SIMD clamp operand order and zero-duration force transitions.
if(MSVC)
    set_source_files_properties(src/particles/particle_force_generators.cpp src/particles/particle_constraints.cpp src/particles/particle_paths.cpp src/particles/particle_world_collision.cpp src/particles/particle_position_initializers.cpp src/particles/particle_fade_operators.cpp src/particles/particle_clamp_operators.cpp src/particles/particle_vector_operators.cpp src/particles/particle_remap_operators.cpp src/particles/particle_velocity_operators.cpp src/particles/particle_cull_operators.cpp src/particles/particle_projected_renderer.cpp src/particles/particle_render_data.cpp src/particles/particle_screen_velocity_renderer.cpp src/particles/particle_model_renderer.cpp src/particles/particle_blob_renderer.cpp src/particles/particle_rope_data.cpp src/particles/particle_rope_renderer.cpp src/particles/particle_trail_renderer.cpp src/particles/particle_sprite_renderer.cpp PROPERTIES COMPILE_OPTIONS "/fp:precise")
endif()
