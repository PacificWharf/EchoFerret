/**
 * @file
 * @brief Defines positional argument metadata.
 */
#pragma once

#include "value_definition.hpp"

#include <string>

namespace cli_parser
{
    /// Describes one positional argument in a command's declaration order.
    struct ArgumentDefinition
    {
        std::string name;        ///< Nonempty key unique within the command.
        std::string summary{};   ///< Short description for help listings.
        bool required = true;    ///< Required arguments precede optional ones.
        ValueDefinition value{}; ///< How to interpret the argument when supplied.
    };
}
