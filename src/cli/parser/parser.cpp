/**
 * @file
 * @brief Resolves command paths against a supplied command hierarchy.
 */
#include "parser.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

namespace cli_parser
{
    ParseResult parse(
        const std::vector<CommandDefinition>& commands,
        const std::vector<std::string_view>& arguments
    )
    {
        ParsedCommand result;

        // A vector reference would stay bound to the top-level commands.
        // We can reassign this read-only span at each level without copying commands.
        std::span<const CommandDefinition> candidates = commands;

        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            // An empty registry at the root still means the first command is unknown.
            if (i > 0 && candidates.empty())
            {
                return ParseError{
                    .code = ParseErrorCode::UnexpectedArgument,
                    .argument_index = i
                };
            }

            const auto match = std::ranges::find(
                candidates, arguments[i], &CommandDefinition::name
            );
            if (match == candidates.end())
            {
                return ParseError{
                    .code = i == 0 ? ParseErrorCode::UnknownCommand
                                   : ParseErrorCode::UnknownSubcommand,
                    .argument_index = i
                };
            }

            result.command_path.push_back(match->name);

            // Search only the matched command's children for the next argument.
            candidates = match->subcommands;
        }

        return result;
    }
}
