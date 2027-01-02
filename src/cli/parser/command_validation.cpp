/**
 * @file
 * @brief Validates command structure, positional arguments and option definitions.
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
             * @param[in] argument_index Position of the argument for an argument error.
             * @param[in] option_index Position of the option for an option error.
             * @param[in] allowed_value_index Position of the offending value, if applicable.
             */
            void add_error(
                DefinitionErrorCode code,
                std::optional<std::size_t> argument_index = std::nullopt,
                std::optional<std::size_t> option_index = std::nullopt,
                std::optional<std::size_t> allowed_value_index = std::nullopt
            )
            {
                errors.push_back(DefinitionError{
                    .code = code,
                    .command_path = command_path,
                    .command_index_path = command_index_path,
                    .argument_index = argument_index,
                    .option_index = option_index,
                    .allowed_value_index = allowed_value_index
                });
            }
        };

        /**
         * @brief Checks a command, argument or option name against the lowercase ASCII rules.
         * @param[in] name The name as declared.
         * @return True if the entire name matches the naming pattern.
         */
        bool is_valid_name(const std::string& name)
        {
            static const std::regex pattern{"^[a-z][a-z0-9]*(-[a-z0-9]+)*$"};
            return std::regex_match(name, pattern);
        }

        /**
         * @brief Checks whether splitting and trimming would change an enumeration choice.
         * @param[in] value The choice as declared in the registry.
         * @return True for a comma anywhere or ASCII whitespace at either end.
         */
        bool would_change_in_collection(std::string_view value)
        {
            // Empty choices already have their own error and no first or last character.
            if (value.empty())
            {
                return false;
            }

            constexpr std::string_view whitespace = " \t\n\r\f\v";
            return value.find(',') != std::string_view::npos ||
                   whitespace.find(value.front()) != std::string_view::npos ||
                   whitespace.find(value.back()) != std::string_view::npos;
        }

        /**
         * @brief Checks the allowed values declared for a positional argument or option.
         * @param[in] definition The declared type and allowed values.
         * @param[in] argument_index Position in the command's arguments, absent for options.
         * @param[in] option_index Position in the command's options, absent for arguments.
         * @param[in,out] state Records errors at the current command path.
         * @param[in] is_collection Whether choices must survive comma splitting and trimming.
         */
        void validate_allowed_values(
            const ValueDefinition& definition,
            std::optional<std::size_t> argument_index,
            std::optional<std::size_t> option_index,
            ValidationState& state,
            bool is_collection = false
        )
        {
            const auto& values = definition.allowed_values;

            if (definition.type != ValueType::Enumeration)
            {
                if (!values.empty())
                {
                    state.add_error(
                        DefinitionErrorCode::UnexpectedAllowedValues, argument_index, option_index
                    );
                }
                return;
            }

            if (values.empty())
            {
                state.add_error(
                    DefinitionErrorCode::MissingAllowedValues, argument_index, option_index
                );
                return;
            }

            std::unordered_set<std::string_view> seen_values;
            for (std::size_t i = 0; i < values.size(); ++i)
            {
                const auto& value = values[i];

                if (value.empty())
                {
                    state.add_error(
                        DefinitionErrorCode::EmptyAllowedValue, argument_index, option_index, i
                    );
                }

                // A repeated empty string violates both rules.
                if (!seen_values.insert(value).second)
                {
                    state.add_error(
                        DefinitionErrorCode::DuplicateAllowedValue, argument_index, option_index, i
                    );
                }

                if (is_collection && would_change_in_collection(value))
                {
                    state.add_error(
                        DefinitionErrorCode::InvalidCollectionAllowedValue,
                        argument_index,
                        option_index,
                        i
                    );
                }
            }
        }

        /**
         * @brief Checks positional argument names, ordering and allowed values within one command.
         * @param[in] arguments Positional arguments in declaration order.
         * @param[in,out] state Records errors at the current command path.
         * @return Names borrowed from the registry for checking conflicts with options.
         */
        std::unordered_set<std::string_view> validate_arguments(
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

                validate_allowed_values(argument.value, i, std::nullopt, state);
            }

            return seen_names;
        }

        /**
         * @brief Checks option names, conflicts and value definitions within one command.
         * @param[in] options Options in declaration order.
         * @param[in] argument_names Positional argument names on the same command.
         * @param[in,out] state Records errors at the current command path.
         */
        void validate_options(
            const std::vector<OptionDefinition>& options,
            const std::unordered_set<std::string_view>& argument_names,
            ValidationState& state
        )
        {
            std::unordered_set<std::string_view> seen_names;

            for (std::size_t i = 0; i < options.size(); ++i)
            {
                const auto& option = options[i];

                if (!is_valid_name(option.name))
                {
                    state.add_error(DefinitionErrorCode::InvalidOptionName, std::nullopt, i);
                }

                if (!seen_names.insert(option.name).second)
                {
                    state.add_error(DefinitionErrorCode::DuplicateOptionName, std::nullopt, i);
                }

                // A repeated option can also conflict with a positional argument.
                if (argument_names.contains(option.name))
                {
                    state.add_error(
                        DefinitionErrorCode::OptionNameConflictsWithArgument, std::nullopt, i
                    );
                }

                if (!option.value)
                {
                    if (option.kind != OptionKind::Flag)
                    {
                        state.add_error(
                            DefinitionErrorCode::MissingOptionValueDefinition, std::nullopt, i
                        );
                    }
                    continue;
                }

                if (option.kind == OptionKind::Flag)
                {
                    state.add_error(
                        DefinitionErrorCode::UnexpectedOptionValueDefinition, std::nullopt, i
                    );
                }

                const bool is_collection = option.kind == OptionKind::Collection;
                if (is_collection && option.value->type == ValueType::String)
                {
                    state.add_error(
                        DefinitionErrorCode::UnsupportedCollectionType, std::nullopt, i
                    );
                }

                // Report allowed-value errors even when the option definition is invalid.
                validate_allowed_values(*option.value, std::nullopt, i, state, is_collection);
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

                if (!command.subcommands.empty() && !command.options.empty())
                {
                    state.add_error(DefinitionErrorCode::OptionsOnCommandGroup);
                }

                const auto argument_names = validate_arguments(command.arguments, state);
                validate_options(command.options, argument_names, state);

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
