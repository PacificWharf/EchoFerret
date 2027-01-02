/**
 * @file
 * @brief Declares the command-line parser.
 */
#pragma once

#include "command_definition.hpp"
#include "parse_result.hpp"

#include <string_view>
#include <vector>

namespace cli_parser
{
    /**
     * @brief Resolves a command path and parses positional arguments, flags and scalar options.
     *
     * @param[in] commands Validated command hierarchy in declaration order.
     * @param[in] arguments Arguments after the executable name, in order.
     * @return The parsed command or the first parse error. An empty argument
     *         list succeeds with an empty command path.
     *
     * @note The argument text must remain valid throughout the call.
     *       The result owns its data.
     */
    [[nodiscard]] ParseResult parse(
        const std::vector<CommandDefinition>& commands,
        const std::vector<std::string_view>& arguments
    );
}
