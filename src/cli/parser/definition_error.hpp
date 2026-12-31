/**
 * @file
 * @brief Describes errors in a command registry.
 */
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace cli_parser
{
    /// The rule a command definition violates.
    enum class DefinitionErrorCode
    {
        InvalidCommandName,  ///< The name violates the command naming rules.
        DuplicateCommandName ///< An earlier sibling has the same name.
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

        /**
         * @brief Compares two command definition errors.
         * @param[in] other The error to compare against.
         * @return True if the code, command path and definition path all match.
         */
        bool operator==(const DefinitionError& other) const = default;
    };

    /// All errors in deterministic order. An empty list indicates success.
    using DefinitionValidationResult = std::vector<DefinitionError>;
}
