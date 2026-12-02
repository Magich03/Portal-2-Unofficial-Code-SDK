foreach(file IN ITEMS
    src/lib/common/puzzlemaker_lib_v143.lib
    src/lib/public/ATI_Compress_MT_VC8.lib
    src/gcsdk/bin/protoc.exe)
    if(NOT EXISTS "${PROJECT_SOURCE_DIR}/${file}")
        message(FATAL_ERROR "Missing local prerequisite: ${file}. See docs/local-dependencies.md before configuring.")
    endif()
endforeach()
