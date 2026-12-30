/**
 * @file
 * @brief Declares the CLI interface shared by the executable and its tests.
 */
#pragma once

#include <string>
#include <string_view>
#include <vector>

/// Echo Ferret command-line interface.
namespace echoferret::cli
{
    /// The exit status and output of one CLI invocation.
    struct CliResult
    {
        int exit_code{};         ///< Status to return to the operating system.
        std::string stdout_text; ///< Text to write to standard output.
        std::string stderr_text; ///< Diagnostics to write to standard error.
    };

    /**
     * @brief Handles one CLI invocation without writing to the console.
     *
     * @param[in] arguments Arguments after the executable name, in order.
     * @return The exit code and both output strings, including any final newlines.
     *
     * @note The argument text must remain valid for the duration of the call.
     */
    CliResult run_cli(const std::vector<std::string_view>& arguments);
}
