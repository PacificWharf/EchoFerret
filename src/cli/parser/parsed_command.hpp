/**
 * @file
 * @brief Defines the result of a successful command parse.
 */
#pragma once

#include <string>
#include <vector>

namespace cli_parser
{
    /// A command selected by the supplied arguments.
    struct ParsedCommand
    {
        /// Command names in order, from the top-level command to the selected subcommand.
        std::vector<std::string> command_path;

        /**
         * @brief Compares two parsed commands.
         * @param[in] other The command to compare against.
         * @return True if all corresponding members are equal.
         */
        bool operator==(const ParsedCommand& other) const = default;
    };
}
