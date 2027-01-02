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
        OptionsOnCommandGroup,   ///< A group declares options.

        InvalidArgumentName,           ///< The argument name violates the naming rules.
        DuplicateArgumentName,         ///< An earlier argument has the same name.
        RequiredArgumentAfterOptional, ///< A required argument follows an optional one.

        InvalidOptionName,               ///< The option name violates the naming rules.
        DuplicateOptionName,             ///< An earlier option has the same name.
        OptionNameConflictsWithArgument, ///< A positional argument has the same name.
        UnexpectedOptionValueDefinition, ///< A flag declares a value definition.
        MissingOptionValueDefinition,    ///< A scalar or collection lacks a value definition.
        UnsupportedCollectionType,       ///< The element type cannot be used in a collection.
        InvalidCollectionAllowedValue,   ///< A choice contains a comma or outer whitespace.

        MissingAllowedValues,    ///< An enumeration declares no allowed values.
        UnexpectedAllowedValues, ///< A non-enumeration declares allowed values.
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
        std::vector<std::size_t> command_index_path;

        /// Zero-based position in the command's arguments for an argument error.
        std::optional<std::size_t> argument_index{};

        /// Zero-based position in the command's options for an option error.
        std::optional<std::size_t> option_index{};

        /// Zero-based position in the argument or option's allowed_values, if applicable.
        std::optional<std::size_t> allowed_value_index{};

        /**
         * @brief Compares two command definition errors.
         * @param[in] other The error to compare against.
         * @return True if the code, both paths and all optional indices match.
         */
        bool operator==(const DefinitionError& other) const = default;
    };

    /// All errors in deterministic order. An empty list indicates success.
    using DefinitionValidationResult = std::vector<DefinitionError>;
}
