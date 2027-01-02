/**
 * @file
 * @brief Declares the parser's shared name validation rule.
 */
#pragma once

#include <string_view>

namespace cli_parser::detail
{
    /**
     * @brief Checks a command, positional argument or option name.
     * @param[in] name The name to check, excluding the "--" prefix for options.
     * @return True if the entire name follows the lowercase ASCII naming rules.
     */
    [[nodiscard]] bool is_valid_name(std::string_view name);
}
