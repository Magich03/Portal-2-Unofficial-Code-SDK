function(portal2_generate_message target schema destination)
    get_filename_component(stem "${schema}" NAME_WE)
    get_filename_component(schema_dir "${schema}" DIRECTORY)
    set(output "${destination}/${stem}.pb.cc")
    add_custom_command(OUTPUT "${output}" "${destination}/${stem}.pb.h"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/protoc_incremental.py"
            "${PROJECT_SOURCE_DIR}/src/gcsdk/bin/protoc.exe"
            "--proto_path=${PROJECT_SOURCE_DIR}/src/thirdparty/protobuf-2.3.0/src"
            "--proto_path=${schema_dir}" "--proto_path=${PROJECT_SOURCE_DIR}/src/gcsdk"
            "--cpp_out=${destination}" "${schema}"
        DEPENDS "${schema}" "${PROJECT_SOURCE_DIR}/src/gcsdk/steammessages.proto"
            "${PROJECT_SOURCE_DIR}/tools/protoc_incremental.py"
        VERBATIM)
    target_sources(${target} PRIVATE "${output}")
endfunction()
foreach(side client server)
    set(output "${PROJECT_SOURCE_DIR}/src/game/${side}/portal2/generated_proto")
    portal2_generate_message(${side} "${PROJECT_SOURCE_DIR}/src/game/shared/base_gcmessages.proto" "${output}")
    portal2_generate_message(${side} "${PROJECT_SOURCE_DIR}/src/gcsdk/steammessages.proto" "${output}")
endforeach()
foreach(schema gcsdk_gcmessages steammessages)
    portal2_generate_message(gcsdk "${PROJECT_SOURCE_DIR}/src/gcsdk/${schema}.proto"
        "${PROJECT_SOURCE_DIR}/src/gcsdk/generated_proto")
endforeach()
