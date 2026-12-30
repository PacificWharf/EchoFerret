/**
 * @file
 * @brief Defines the errors reported during command parsing.
 */
#pragma once

#include <cstddef>

namespace cli_parser
{
    /// The reason command parsing stopped.
    enum class ParseErrorCode
    {
        UnknownCommand,    ///< No top-level command matches the first argument.
        UnknownSubcommand, ///< The selected group has no child with this name.
        UnexpectedArgument ///< The selected command accepts no argument here.
    };

    /// The first error encountered while parsing a command.
    struct ParseError
    {
        ParseErrorCode code; ///< What went wrong.

        /// Zero-based index of the offending argument, excluding the executable name.
        std::size_t argument_index;

        /**
         * @brief Compares two parse errors.
         * @param[in] other The error to compare against.
         * @return True if both the error code and argument index match.
         */
        bool operator==(const ParseError& other) const = default;
    };
}
