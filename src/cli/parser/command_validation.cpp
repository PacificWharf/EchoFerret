/**
 * @file
 * @brief Validates command names and sibling uniqueness throughout a registry.
 */
#include "command_validation.hpp"

#include <cstddef>
#include <regex>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cli_parser
{
    namespace
    {
        /// Shared by all levels of a single registry traversal.
        struct ValidationState
        {
            std::vector<std::string> command_path;    ///< Names along the current path.
            std::vector<std::size_t> definition_path; ///< Matching zero-based sibling indices.
            DefinitionValidationResult errors;        ///< Errors in traversal order.
        };

        /**
         * @brief Checks a command name against the lowercase ASCII naming rules.
         * @param[in] name The command name as declared.
         * @return True if the entire name matches the command naming pattern.
         */
        bool is_valid_command_name(const std::string& name)
        {
            static const std::regex pattern{"^[a-z][a-z0-9]*(-[a-z0-9]+)*$"};
            return std::regex_match(name, pattern);
        }

        /**
         * @brief Checks each sibling before descending into its children.
         * @param[in] commands Sibling definitions in declaration order.
         * @param[in,out] state Accumulates errors and tracks the current path.
         */
        void validate_level(const std::vector<CommandDefinition>& commands, ValidationState& state)
        {
            // Each parent has its own set of names, borrowed from the registry.
            std::unordered_set<std::string_view> seen_names;

            for (std::size_t i = 0; i < commands.size(); ++i)
            {
                const auto& command = commands[i];
                state.command_path.push_back(command.name);
                state.definition_path.push_back(i);

                if (!is_valid_command_name(command.name))
                {
                    state.errors.push_back(DefinitionError{
                        .code = DefinitionErrorCode::InvalidCommandName,
                        .command_path = state.command_path,
                        .definition_path = state.definition_path
                    });
                }

                // Even an invalid name can duplicate an earlier sibling.
                if (!seen_names.insert(command.name).second)
                {
                    state.errors.push_back(DefinitionError{
                        .code = DefinitionErrorCode::DuplicateCommandName,
                        .command_path = state.command_path,
                        .definition_path = state.definition_path
                    });
                }

                if (!command.subcommands.empty())
                {
                    validate_level(command.subcommands, state);
                }

                // Restore the parent's path before visiting the next sibling.
                state.command_path.pop_back();
                state.definition_path.pop_back();
            }
        }
    }

    DefinitionValidationResult validate_commands(
        const std::vector<CommandDefinition>& commands
    )
    {
        ValidationState state;
        validate_level(commands, state);
        return std::move(state.errors);
    }
}
