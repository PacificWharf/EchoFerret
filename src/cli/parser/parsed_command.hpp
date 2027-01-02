/**
 * @file
 * @brief Defines the result of a successful command parse.
 */
#pragma once

#include "argument_value.hpp"

#include <map>
#include <string>
#include <unordered_set>
#include <vector>

namespace cli_parser
{
    /// A command selected by the supplied arguments.
    struct ParsedCommand
    {
        /// Command names in order, from the top-level command to the selected subcommand.
        std::vector<std::string> command_path{};

        /// Converted positional values keyed by argument name. Omitted arguments have no entry.
        std::map<std::string, ArgumentValue> positional_arguments{};

        /// Supplied flag names without the "--" prefix. Only presence matters.
        std::unordered_set<std::string> flags{};

        /// Converted scalar values keyed by option name without the "--" prefix.
        std::map<std::string, ArgumentValue> scalar_options{};

        /// Converted elements in input order, keyed by option name without the "--" prefix.
        std::map<std::string, std::vector<ArgumentValue>> collection_options{};

        /**
         * @brief Compares two parsed commands.
         * @param[in] other The command to compare against.
         * @return True if all corresponding members are equal.
         */
        bool operator==(const ParsedCommand& other) const = default;
    };
}
