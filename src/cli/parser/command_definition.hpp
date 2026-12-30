/**
 * @file
 * @brief Defines the metadata for a command and its subcommands.
 */
#pragma once

#include <string>
#include <vector>

/// Application-independent command-line parsing.
namespace cli_parser
{
    /// A command with children is a group. A command without children is executable.
    struct CommandDefinition
    {
        std::string name;    ///< Case-sensitive name at this level of the hierarchy.
        std::string summary; ///< Short description for help listings.

        /// Immediate subcommands in the order they should appear in help.
        std::vector<CommandDefinition> subcommands{};
    };
}
