/**
 * @file
 * @brief Validates command, positional argument and option names.
 */
#include "name_validation.hpp"

#include <regex>

namespace cli_parser::detail
{
    bool is_valid_name(std::string_view name)
    {
        static const std::regex pattern{"^[a-z][a-z0-9]*(-[a-z0-9]+)*$"};
        return std::regex_match(name.begin(), name.end(), pattern);
    }
}
