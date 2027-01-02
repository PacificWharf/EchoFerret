/**
 * @file
 * @brief Resolves command paths and parses positional arguments, flags and scalar options.
 */
#include "parser.hpp"

#include "argument_conversion.hpp"
#include "name_validation.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>

namespace cli_parser
{
    namespace
    {
        /// Tracks progress through the original input during one call to parse().
        struct ParseState
        {
            const std::vector<std::string_view>& arguments; ///< Input after the executable name.
            std::size_t index = 0; ///< Next unconsumed token, or arguments.size() at the end.
            ParsedCommand result{}; ///< Command data collected so far.
        };

        /**
         * @brief Consumes positional values in declaration order.
         * @param[in] command The selected executable command.
         * @param[in,out] state Stores converted values and tracks the next input token.
         * @return The first positional argument error or std::nullopt on success.
         */
        std::optional<ParseError> parse_positional_arguments(
            const CommandDefinition& command,
            ParseState& state
        )
        {
            for (const auto& definition : command.arguments)
            {
                // Leave the first option unconsumed, even for a string argument.
                if (state.index == state.arguments.size() ||
                    state.arguments[state.index].starts_with("--"))
                {
                    if (definition.required)
                    {
                        return ParseError{
                            .code = ParseErrorCode::MissingRequiredArgument,
                            .argument_name = definition.name
                        };
                    }

                    // In a validated registry, all remaining arguments are optional.
                    break;
                }

                auto value = convert_argument_value(definition.value, state.arguments[state.index]);
                if (!value)
                {
                    return ParseError{
                        .code = ParseErrorCode::InvalidArgumentValue,
                        .argument_index = state.index,
                        .argument_name = definition.name,
                        .expected_type = definition.value.type
                    };
                }

                // Move the converted value out of the optional and into the result.
                state.result.positional_arguments.emplace(definition.name, std::move(*value));
                ++state.index;
            }

            return std::nullopt;
        }

        /**
         * @brief Converts and stores the single value following a scalar option.
         * @param[in] option A validated scalar option with a value definition.
         * @param[in,out] state Points to the option name and advances past its value on success.
         * @return A duplicate, missing value or conversion error, or std::nullopt on success.
         */
        std::optional<ParseError> parse_scalar_option(
            const OptionDefinition& option,
            ParseState& state
        )
        {
            // A repeated option is already an error, even if its second value is missing.
            if (state.result.scalar_options.contains(option.name))
            {
                return ParseError{
                    .code = ParseErrorCode::DuplicateOption,
                    .argument_index = state.index,
                    .option_name = option.name
                };
            }

            const auto value_index = state.index + 1;
            if (value_index == state.arguments.size() ||
                state.arguments[value_index].starts_with("--"))
            {
                return ParseError{
                    .code = ParseErrorCode::MissingOptionValue,
                    .argument_index = state.index,
                    .option_name = option.name
                };
            }

            // Registry validation guarantees a value definition for every scalar option.
            const auto& definition = *option.value;
            auto value = convert_argument_value(definition, state.arguments[value_index]);
            if (!value)
            {
                return ParseError{
                    .code = ParseErrorCode::InvalidOptionValue,
                    .argument_index = value_index,
                    .option_name = option.name,
                    .expected_type = definition.type
                };
            }

            state.result.scalar_options.emplace(option.name, std::move(*value));
            state.index += 2;
            return std::nullopt;
        }

        /**
         * @brief Parses one option after the positional arguments.
         * @param[in] command The selected executable command.
         * @param[in,out] state Tracks the next input token and stores flags and scalar values.
         * @return An option or value error, or std::nullopt after consuming the option.
         */
        std::optional<ParseError> parse_option(
            const CommandDefinition& command,
            ParseState& state
        )
        {
            const auto token = state.arguments[state.index];
            if (!token.starts_with("--"))
            {
                return ParseError{
                    .code = token.starts_with('-') ? ParseErrorCode::InvalidOptionSyntax
                                                   : ParseErrorCode::UnexpectedArgument,
                    .argument_index = state.index
                };
            }

            // Option definitions store the name without "--". The view borrows the input.
            const auto name = token.substr(2);
            if (!detail::is_valid_name(name))
            {
                return ParseError{
                    .code = ParseErrorCode::InvalidOptionSyntax,
                    .argument_index = state.index
                };
            }

            const auto match = std::ranges::find(command.options, name, &OptionDefinition::name);
            if (match == command.options.end())
            {
                return ParseError{
                    .code = ParseErrorCode::UnknownOption,
                    .argument_index = state.index
                };
            }

            if (match->kind == OptionKind::Scalar)
            {
                return parse_scalar_option(*match, state);
            }

            // Collection parsing is still pending.
            if (match->kind != OptionKind::Flag)
            {
                return ParseError{
                    .code = ParseErrorCode::UnexpectedArgument,
                    .argument_index = state.index
                };
            }

            // insert().second is false when the set already contains this flag.
            if (!state.result.flags.insert(match->name).second)
            {
                return ParseError{
                    .code = ParseErrorCode::DuplicateOption,
                    .argument_index = state.index,
                    .option_name = match->name
                };
            }

            ++state.index;
            return std::nullopt;
        }
    }

    ParseResult parse(
        const std::vector<CommandDefinition>& commands,
        const std::vector<std::string_view>& arguments
    )
    {
        ParseState state{.arguments = arguments};

        // A vector reference would stay bound to the top-level commands.
        // We can reassign this read-only span at each level without copying commands.
        std::span<const CommandDefinition> candidates = commands;

        while (state.index < state.arguments.size())
        {
            const auto match = std::ranges::find(
                candidates, state.arguments[state.index], &CommandDefinition::name
            );
            if (match == candidates.end())
            {
                return ParseError{
                    .code = state.index == 0 ? ParseErrorCode::UnknownCommand
                                             : ParseErrorCode::UnknownSubcommand,
                    .argument_index = state.index
                };
            }

            state.result.command_path.push_back(match->name);
            ++state.index;

            // Check required arguments even when the command was the last input token.
            if (match->subcommands.empty())
            {
                if (auto error = parse_positional_arguments(*match, state))
                {
                    return std::move(*error);
                }

                // Once options begin, never resume positional parsing.
                while (state.index < state.arguments.size())
                {
                    if (auto error = parse_option(*match, state))
                    {
                        return std::move(*error);
                    }
                }
                break;
            }

            // Search only the matched command's children for the next argument.
            candidates = match->subcommands;
        }

        return std::move(state.result);
    }
}
