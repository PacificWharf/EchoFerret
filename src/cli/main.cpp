/**
 * @file
 * @brief Command-line entry point for Echo Ferret.
 */
#include "cli.hpp"

#include <iostream>
#include <string_view>
#include <vector>

/**
 * @brief Passes arguments to the CLI and writes its output and diagnostics.
 *
 * @param argc Number of arguments, including the program name.
 * @param argv Command-line arguments.
 * @return The exit code selected by the CLI.
 */
int main(int argc, char* argv[])
{
    /// Arguments for run_cli(), excluding the program name in argv[0].
    /// Each view borrows text from argv, which stays valid throughout the call.
    std::vector<std::string_view> arguments;
    for (int i = 1; i < argc; ++i)
    {
        arguments.emplace_back(argv[i]);
    }

    const auto result = echoferret::cli::run_cli(arguments);

    std::cout << result.stdout_text;
    std::cerr << result.stderr_text;

    return result.exit_code;
}
