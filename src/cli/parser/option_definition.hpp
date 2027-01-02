/**
 * @file
 * @brief Defines command-line option metadata.
 */
#pragma once

#include "value_definition.hpp"

#include <optional>
#include <string>

namespace cli_parser
{
    /// How the parser should interpret input after an option name.
    enum class OptionKind
    {
        Flag,      ///< Record presence without consuming a value.
        Scalar,    ///< Convert the next token to a single value.
        Collection ///< Split the next token at commas and convert each element.
    };

    /// Describes one option accepted by an executable command.
    struct OptionDefinition
    {
        std::string name;                   ///< Option name without the leading "--".
        std::string summary{};              ///< Short description for help listings.
        OptionKind kind = OptionKind::Flag; ///< How to handle the option's input.

        /// Required for scalars and collection elements. Leave empty for flags.
        std::optional<ValueDefinition> value{};
    };
}
