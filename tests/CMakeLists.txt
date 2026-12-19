# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Patrick Lavoie
# https://github.com/lavoiepatrick/cxxopts-helper

include(FetchContent)

find_package(cxxopts QUIET)
if(NOT cxxopts_FOUND)
    FetchContent_Declare(
        cxxopts
        GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
        GIT_TAG v3.3.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(cxxopts)
endif()

find_package(Catch2 3.7.1 QUIET)
if(NOT Catch2_FOUND)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(Catch2)
endif()

find_package(fkYAML QUIET)
if(NOT fkYAML_FOUND)
    FetchContent_Declare(
        fkYAML
        GIT_REPOSITORY https://github.com/fktn-k/fkYAML.git
        GIT_TAG v0.4.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(fkYAML)
endif()

add_executable(cxxopts_helper_tests test_binder.cpp)
target_link_libraries(cxxopts_helper_tests PRIVATE
    cxxopts_helper::cxxopts_helper
    cxxopts::cxxopts
    fkYAML::fkYAML
    Catch2::Catch2WithMain
)
target_compile_features(cxxopts_helper_tests PRIVATE cxx_std_23)
if(MSVC)
    target_compile_options(cxxopts_helper_tests PRIVATE /W4)
else()
    target_compile_options(cxxopts_helper_tests PRIVATE -Wall -Wextra -pedantic -Werror)
endif()

add_test(NAME cxxopts_helper_tests COMMAND cxxopts_helper_tests)
