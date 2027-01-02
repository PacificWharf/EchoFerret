/**
 * @file
 * @brief Resolves command paths and parses their positional arguments.
 */
#include "parser.hpp"

#include "argument_conversion.hpp"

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
                break;
            }

            // Search only the matched command's children for the next argument.
            candidates = match->subcommands;
        }

        // Until option parsing is available, reject any unconsumed input.
        if (state.index < state.arguments.size())
        {
            return ParseError{
                .code = ParseErrorCode::UnexpectedArgument,
                .argument_index = state.index
            };
        }

        return std::move(state.result);
    }
}
