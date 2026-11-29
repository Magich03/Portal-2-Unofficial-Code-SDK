cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Portal2Interfaces LANGUAGES CXX)
    include(CTest)
endif()
add_library(interfaces STATIC interfaces.cpp)
add_library(Portal2SDK::interfaces ALIAS interfaces)
target_include_directories(interfaces PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../public>"
    "$<INSTALL_INTERFACE:include>")
target_compile_features(interfaces PUBLIC cxx_std_14)
if(BUILD_TESTING)
    add_executable(interfaces_test "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/tests/interfaces_test.cpp")
    target_link_libraries(interfaces_test PRIVATE interfaces)
    add_test(NAME interfaces_lifecycle COMMAND interfaces_test)
endif()

# This package contains only the standalone source-built interface service library.
# It does not claim to package the remaining game SDK or engine libraries.
include(GNUInstallDirs)
install(TARGETS interfaces EXPORT Portal2InterfacesTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../public/interfaces/interfaces.h"
    DESTINATION include/interfaces)
install(EXPORT Portal2InterfacesTargets
    FILE Portal2InterfacesConfig.cmake NAMESPACE Portal2SDK::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Portal2Interfaces)
