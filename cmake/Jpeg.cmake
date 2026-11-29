# Build the pinned upstream release out of tree, as upstream requires.
include(ExternalProject)
set(P2_JPEG_BINARY_DIR "${PROJECT_BINARY_DIR}/third_party/jpeg")
ExternalProject_Add(portal2_jpeg_source
    SOURCE_DIR "${PROJECT_SOURCE_DIR}/src/third_party/libjpeg-turbo"
    BINARY_DIR "${P2_JPEG_BINARY_DIR}"
    DOWNLOAD_COMMAND ""
    UPDATE_COMMAND ""
    CMAKE_ARGS
        -DENABLE_SHARED=OFF -DENABLE_STATIC=ON
        -DWITH_TURBOJPEG=OFF -DWITH_JPEG7=OFF -DWITH_JPEG8=OFF
        -DWITH_CRT_DLL=OFF -DWITH_SIMD=OFF -DWITH_TOOLS=ON -DWITH_TESTS=ON
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --config $<CONFIG> --parallel 1 -- /nr:false
    BUILD_ALWAYS ON
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS "${P2_JPEG_BINARY_DIR}/$<CONFIG>/jpeg-static.lib")
add_library(jpeglib STATIC IMPORTED GLOBAL)
set_target_properties(jpeglib PROPERTIES
    IMPORTED_LOCATION "${P2_JPEG_BINARY_DIR}/RelWithDebInfo/jpeg-static.lib"
    IMPORTED_LOCATION_DEBUG "${P2_JPEG_BINARY_DIR}/Debug/jpeg-static.lib"
    IMPORTED_LOCATION_RELEASE "${P2_JPEG_BINARY_DIR}/Release/jpeg-static.lib"
    IMPORTED_LOCATION_RELWITHDEBINFO "${P2_JPEG_BINARY_DIR}/RelWithDebInfo/jpeg-static.lib"
    IMPORTED_LOCATION_MINSIZEREL "${P2_JPEG_BINARY_DIR}/MinSizeRel/jpeg-static.lib")
add_dependencies(jpeglib portal2_jpeg_source)
if(BUILD_TESTING)
    add_executable(jpeg_api_test tools/tests/jpeg_api_test.cpp)
    target_include_directories(jpeg_api_test PRIVATE src/public)
    target_compile_definitions(jpeg_api_test PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(jpeg_api_test PRIVATE jpeglib)
    add_test(NAME jpeg_existing_game_api COMMAND jpeg_api_test)
endif()
