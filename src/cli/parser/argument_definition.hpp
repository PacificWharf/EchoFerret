/**
 * @file
 * @brief Defines positional argument metadata.
 */
#pragma once

#include "value_definition.hpp"

#include <string>
#include <vector>

namespace cli_parser
{
    /// Describes one positional argument in a command's declaration order.
    struct ArgumentDefinition
    {
        std::string name;                   ///< Nonempty key unique within the command.
        ValueType type = ValueType::String; ///< How to interpret the input.
        bool required = true;               ///< Required arguments precede optional ones.

        /// Accepted spellings for an enumeration, in help listing order.
        std::vector<std::string> allowed_values{};
    };
}
