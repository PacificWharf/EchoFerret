/**
 * @file
 * @brief Defines the errors reported during command parsing.
 */
#pragma once

#include "value_definition.hpp"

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
        InvalidArgumentValue,    ///< A positional value failed conversion.

        UnknownOption,              ///< The selected command has no option with this name.
        InvalidOptionSyntax,        ///< The option uses an unsupported spelling.
        DuplicateOption,            ///< The same option or flag was supplied again.
        MissingOptionValue,         ///< A scalar or collection option has no value token.
        InvalidOptionValue,         ///< A scalar value or collection element failed conversion.
        EmptyCollectionElement,     ///< An element is empty after trimming.
        DuplicateCollectionElement  ///< An element repeats an earlier converted value.
    };

    /// The first error encountered while parsing a command.
    struct ParseError
    {
        ParseErrorCode code; ///< What went wrong.

        /// Zero-based input index excluding the executable. A missing option value points
        /// to its option. A missing required positional argument has no input index.
        std::optional<std::size_t> argument_index{};

        /// Declared name of a missing or invalid positional argument.
        std::optional<std::string> argument_name{};

        /// Declared option name without "--", absent for unknown or malformed options.
        std::optional<std::string> option_name{};

        /// Declared type expected when conversion fails, including for collection elements.
        std::optional<ValueType> expected_type{};

        /// Zero-based position within a collection value, counting empty elements.
        std::optional<std::size_t> element_index{};

        /**
         * @brief Compares two parse errors.
         * @param[in] other The error to compare against.
         * @return True if the error code and all optional fields match.
         */
        bool operator==(const ParseError& other) const = default;
    };
}
