/**
 * @file
 * @brief Validates command names, group structure and positional argument definitions.
 */
#include "command_validation.hpp"

#include <cstddef>
#include <optional>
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
            std::vector<std::string> command_path;       ///< Names along the current path.
            std::vector<std::size_t> command_index_path; ///< Matching zero-based sibling indices.
            DefinitionValidationResult errors;           ///< Errors in traversal order.

            /**
             * @brief Records an error at the current command path.
             * @param[in] code The rule that failed.
             * @param[in] argument_index Position of the argument, absent for command errors.
             * @param[in] allowed_value_index Position of the offending value, if applicable.
             */
            void add_error(
                DefinitionErrorCode code,
                std::optional<std::size_t> argument_index = std::nullopt,
                std::optional<std::size_t> allowed_value_index = std::nullopt
            )
            {
                errors.push_back(DefinitionError{
                    .code = code,
                    .command_path = command_path,
                    .command_index_path = command_index_path,
                    .argument_index = argument_index,
                    .allowed_value_index = allowed_value_index
                });
            }
        };

        /**
         * @brief Checks a command or argument name against the lowercase ASCII naming rules.
         * @param[in] name The name as declared.
         * @return True if the entire name matches the naming pattern.
         */
        bool is_valid_name(const std::string& name)
        {
            static const std::regex pattern{"^[a-z][a-z0-9]*(-[a-z0-9]+)*$"};
            return std::regex_match(name, pattern);
        }

        /**
         * @brief Checks the allowed values declared for one positional argument.
         * @param[in] definition The declared type and allowed values.
         * @param[in] argument_index Zero-based position in the command's arguments.
         * @param[in,out] state Records errors at the current command path.
         */
        void validate_allowed_values(
            const ValueDefinition& definition,
            std::size_t argument_index,
            ValidationState& state
        )
        {
            const auto& values = definition.allowed_values;

            if (definition.type != ValueType::Enumeration)
            {
                if (!values.empty())
                {
                    state.add_error(DefinitionErrorCode::UnexpectedAllowedValues, argument_index);
                }
                return;
            }

            if (values.empty())
            {
                state.add_error(DefinitionErrorCode::MissingAllowedValues, argument_index);
                return;
            }

            std::unordered_set<std::string_view> seen_values;
            for (std::size_t i = 0; i < values.size(); ++i)
            {
                const auto& value = values[i];

                if (value.empty())
                {
                    state.add_error(DefinitionErrorCode::EmptyAllowedValue, argument_index, i);
                }

                // A repeated empty string violates both rules.
                if (!seen_values.insert(value).second)
                {
                    state.add_error(DefinitionErrorCode::DuplicateAllowedValue, argument_index, i);
                }
            }
        }

        /**
         * @brief Checks positional argument names, ordering and allowed values within one command.
         * @param[in] arguments Positional arguments in declaration order.
         * @param[in,out] state Records errors at the current command path.
         */
        void validate_arguments(
            const std::vector<ArgumentDefinition>& arguments,
            ValidationState& state
        )
        {
            std::unordered_set<std::string_view> seen_names;
            bool seen_optional = false;

            for (std::size_t i = 0; i < arguments.size(); ++i)
            {
                const auto& argument = arguments[i];

                if (!is_valid_name(argument.name))
                {
                    state.add_error(DefinitionErrorCode::InvalidArgumentName, i);
                }

                if (!seen_names.insert(argument.name).second)
                {
                    state.add_error(DefinitionErrorCode::DuplicateArgumentName, i);
                }

                if (!argument.required)
                {
                    seen_optional = true;
                }
                else if (seen_optional)
                {
                    state.add_error(DefinitionErrorCode::RequiredArgumentAfterOptional, i);
                }

                validate_allowed_values(argument.value, i, state);
            }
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
                state.command_index_path.push_back(i);

                if (!is_valid_name(command.name))
                {
                    state.add_error(DefinitionErrorCode::InvalidCommandName);
                }

                // Even an invalid name can duplicate an earlier sibling.
                if (!seen_names.insert(command.name).second)
                {
                    state.add_error(DefinitionErrorCode::DuplicateCommandName);
                }

                if (!command.subcommands.empty() && !command.arguments.empty())
                {
                    state.add_error(DefinitionErrorCode::ArgumentsOnCommandGroup);
                }

                validate_arguments(command.arguments, state);

                if (!command.subcommands.empty())
                {
                    validate_level(command.subcommands, state);
                }

                // Restore the parent's path before visiting the next sibling.
                state.command_path.pop_back();
                state.command_index_path.pop_back();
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
