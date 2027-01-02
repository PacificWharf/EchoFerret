add_library(cli_parser STATIC
    parser.cpp
    command_validation.cpp
    name_validation.cpp
    argument_conversion.cpp
    collection_conversion.cpp
)
target_include_directories(cli_parser PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(cli_parser PUBLIC cxx_std_20)
set_target_properties(cli_parser PROPERTIES CXX_EXTENSIONS OFF)
