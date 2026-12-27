cmake_minimum_required(VERSION 3.13)

project(EchoFerret
    VERSION 0.1.0
    DESCRIPTION "Policy-driven security monitoring daemon for Linux"
    LANGUAGES CXX
)

configure_file(src/version.hpp.in version.hpp @ONLY)
add_executable(echoferret src/main.cpp)
target_include_directories(echoferret PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_features(echoferret PRIVATE cxx_std_20)
set_target_properties(echoferret PROPERTIES CXX_EXTENSIONS OFF)
