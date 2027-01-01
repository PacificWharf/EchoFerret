/**
 * @file
 * @brief Defines positional argument metadata and supported scalar types.
 */
#pragma once

#include <string>
#include <vector>

namespace cli_parser
{
    /// How the parser should interpret a single input value.
    enum class ArgumentType
    {
        String,          ///< Preserve the supplied text exactly.
        Integer,         ///< Signed 64-bit decimal integer.
        UnsignedInteger, ///< Unsigned 64-bit decimal integer without a sign.
        Float,           ///< Finite double-precision number.
        Boolean,         ///< Exactly "true" or "false".
        Enumeration      ///< Exact, case-sensitive match from the allowed values.
    };

    /// Describes one positional argument in a command's declaration order.
    struct ArgumentDefinition
    {
        std::string name;                         ///< Nonempty key unique within the command.
        ArgumentType type = ArgumentType::String; ///< How to interpret the input.
        bool required = true;                     ///< Required arguments precede optional ones.

        /// Accepted spellings for an enumeration, in help listing order.
        std::vector<std::string> allowed_values{};
    };
}
