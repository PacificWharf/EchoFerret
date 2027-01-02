find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(echoferret_tests
    version.unit.test.cpp
    cli/cli.unit.test.cpp
    cli/parser/parser.unit.test.cpp
    cli/parser/command_validation.unit.test.cpp
    cli/parser/argument_conversion.unit.test.cpp
    cli/parser/collection_conversion.unit.test.cpp
)
set_target_properties(echoferret_tests PROPERTIES
    CXX_EXTENSIONS OFF
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
)
target_include_directories(echoferret_tests PRIVATE "${PROJECT_BINARY_DIR}")
target_compile_definitions(echoferret_tests PRIVATE EXPECTED_VERSION="${PROJECT_VERSION}")
target_link_libraries(echoferret_tests PRIVATE
    echoferret_cli
    cli_parser
    GTest::gtest_main
)

gtest_discover_tests(echoferret_tests PROPERTIES LABELS unit)
