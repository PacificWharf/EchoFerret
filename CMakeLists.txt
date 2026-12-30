cmake_minimum_required(VERSION 3.13)

project(EchoFerret
    VERSION 0.1.0
    DESCRIPTION "Policy-driven security monitoring daemon for Linux"
    LANGUAGES CXX
)

configure_file(src/version.hpp.in version.hpp @ONLY)

add_subdirectory(src/cli/parser)

add_library(echoferret_cli STATIC src/cli/cli.cpp)
target_include_directories(echoferret_cli
    PUBLIC src/cli
    PRIVATE "${CMAKE_CURRENT_BINARY_DIR}"
)
target_compile_features(echoferret_cli PUBLIC cxx_std_20)
set_target_properties(echoferret_cli PROPERTIES CXX_EXTENSIONS OFF)

add_executable(echoferret src/cli/main.cpp)
target_link_libraries(echoferret PRIVATE echoferret_cli)
set_target_properties(echoferret PROPERTIES CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build the Echo Ferret tests" OFF)
if(BUILD_TESTING)
    if(CMAKE_VERSION VERSION_LESS 3.20)
        message(FATAL_ERROR "Testing requires CMake 3.20 or newer for ctest --test-dir")
    endif()

    enable_testing()
    add_subdirectory(tests)
endif()
