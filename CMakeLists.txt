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

option(BUILD_TESTING "Build the Echo Ferret tests" OFF)
if(BUILD_TESTING)
    if(CMAKE_VERSION VERSION_LESS 3.20)
        message(FATAL_ERROR "Testing requires CMake 3.20 or newer for ctest --test-dir")
    endif()

    enable_testing()
    find_package(GTest REQUIRED)
    include(GoogleTest)

    add_executable(echoferret_tests tests/version_test.cpp)
    target_compile_features(echoferret_tests PRIVATE cxx_std_20)
    set_target_properties(echoferret_tests PROPERTIES CXX_EXTENSIONS OFF)
    target_include_directories(echoferret_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_compile_definitions(echoferret_tests PRIVATE EXPECTED_VERSION="${PROJECT_VERSION}")
    target_link_libraries(echoferret_tests PRIVATE GTest::gtest_main)

    gtest_discover_tests(echoferret_tests)
endif()
