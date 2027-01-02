/**
 * @file
 * @brief Declares validation for command definitions.
 */
#pragma once

#include "command_definition.hpp"
#include "definition_error.hpp"

#include <vector>

namespace cli_parser
{
    /**
     * @brief Checks command names, sibling uniqueness, group structure, positional
     *        arguments and option definitions at every level.
     *
     * @param[in] commands Top-level commands and their nested subcommands.
     * @return All definition errors in deterministic order, or an empty
     *         vector if the registry is valid.
     *
     * @note Summaries may be empty. Applications decide what help text to require.
     */
    [[nodiscard]] DefinitionValidationResult validate_commands(
        const std::vector<CommandDefinition>& commands
    );
}
