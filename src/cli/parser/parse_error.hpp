/**
 * @file
 * @brief Defines the errors reported during command parsing.
 */
#pragma once

#include "argument_definition.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace cli_parser
{
    /// The reason command parsing stopped.
    enum class ParseErrorCode
    {
        UnknownCommand,          ///< No top-level command matches the first argument.
        UnknownSubcommand,       ///< The selected group has no child with this name.
        UnexpectedArgument,      ///< The selected command accepts no argument here.
        MissingRequiredArgument, ///< A required positional argument was omitted.
        InvalidArgumentValue     ///< The supplied value violates the declared argument type.
    };

    /// The first error encountered while parsing a command.
    struct ParseError
    {
        ParseErrorCode code; ///< What went wrong.

        /// Zero-based input index excluding the executable, absent for a missing argument.
        std::optional<std::size_t> argument_index{};

        /// Declared name of a missing or invalid positional argument.
        std::optional<std::string> argument_name{};

        /// Declared type expected for an invalid value.
        std::optional<ArgumentType> expected_type{};

        /**
         * @brief Compares two parse errors.
         * @param[in] other The error to compare against.
         * @return True if the error code and all optional fields match.
         */
        bool operator==(const ParseError& other) const = default;
    };
}
