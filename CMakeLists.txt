# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Patrick Lavoie
# https://github.com/lavoiepatrick/cxxopts-helper

cmake_minimum_required(VERSION 3.21)

project(cxxopts_helper VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(cxxopts_helper INTERFACE)
add_library(cxxopts_helper::cxxopts_helper ALIAS cxxopts_helper)

target_include_directories(cxxopts_helper INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(cxxopts_helper INTERFACE cxx_std_20)

install(TARGETS cxxopts_helper
    EXPORT cxxopts_helperTargets
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT cxxopts_helperTargets
    FILE cxxopts_helperTargets.cmake
    NAMESPACE cxxopts_helper::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxxopts_helper
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/cxxopts_helperConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cxxopts_helperConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxxopts_helper
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/cxxopts_helperConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/cxxopts_helperConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/cxxopts_helperConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxxopts_helper
)

option(CXXOPTS_HELPER_BUILD_TESTS "Build cxxopts_helper unit tests" ${PROJECT_IS_TOP_LEVEL})
if(CXXOPTS_HELPER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
