/**
 * @file
 * @brief Describes errors in a command registry.
 */
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace cli_parser
{
    /// The rule a command definition violates.
    enum class DefinitionErrorCode
    {
        InvalidCommandName,      ///< The name violates the command naming rules.
        DuplicateCommandName,    ///< An earlier sibling has the same name.
        ArgumentsOnCommandGroup, ///< A group declares positional arguments.

        InvalidArgumentName,           ///< The argument name violates the naming rules.
        DuplicateArgumentName,         ///< An earlier argument has the same name.
        RequiredArgumentAfterOptional, ///< A required argument follows an optional one.

        MissingAllowedValues,    ///< An enumeration declares no allowed values.
        UnexpectedAllowedValues, ///< A different argument type declares allowed values.
        DuplicateAllowedValue,   ///< An earlier enumeration value has the same spelling.
        EmptyAllowedValue        ///< An enumeration value is an empty string.
    };

    /// One problem found while validating a command hierarchy.
    struct DefinitionError
    {
        DefinitionErrorCode code; ///< The rule that failed.

        /// Names from the root through the offending definition, as declared.
        std::vector<std::string> command_path;

        /// Zero-based indices matching command_path, starting in the top-level
        /// registry and continuing through each parent's subcommands.
        std::vector<std::size_t> definition_path;

        /// Zero-based position in the command's arguments, absent for command errors.
        std::optional<std::size_t> argument_index{};

        /// Zero-based position in that argument's allowed_values, if a specific value failed.
        std::optional<std::size_t> allowed_value_index{};

        /**
         * @brief Compares two command definition errors.
         * @param[in] other The error to compare against.
         * @return True if the code, both paths and both optional indices match.
         */
        bool operator==(const DefinitionError& other) const = default;
    };

    /// All errors in deterministic order. An empty list indicates success.
    using DefinitionValidationResult = std::vector<DefinitionError>;
}
