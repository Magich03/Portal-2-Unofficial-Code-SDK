find_package(Python3 REQUIRED COMPONENTS Interpreter)
foreach(side client server)
    set(scripts vscript_${side})
    if(side STREQUAL "server")
        list(APPEND scripts spawn_helper)
    endif()
    foreach(script IN LISTS scripts)
        set(input "${PROJECT_SOURCE_DIR}/src/game/${side}/${script}.nut")
        set(output "${PROJECT_BINARY_DIR}/${script}_nut.h")
        add_custom_command(OUTPUT "${output}"
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/text_to_array.py"
                "${input}" "g_Script_${script}" "${output}"
            DEPENDS "${input}" "${PROJECT_SOURCE_DIR}/tools/text_to_array.py"
            VERBATIM)
        target_sources(${side} PRIVATE "${output}")
    endforeach()
endforeach()
