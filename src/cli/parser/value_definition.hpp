/**
 * @file
 * @brief Defines the supported scalar types and their conversion rules.
 */
#pragma once

#include <string>
#include <vector>

namespace cli_parser
{
    /// How the parser should interpret a single input value.
    enum class ValueType
    {
        String,          ///< Preserve the supplied text exactly.
        Integer,         ///< Signed 64-bit decimal integer.
        UnsignedInteger, ///< Unsigned 64-bit decimal integer without a sign.
        Float,           ///< Finite double-precision number.
        Boolean,         ///< Exactly "true" or "false".
        Enumeration      ///< Exact, case-sensitive match from the allowed values.
    };

    /// Describes one value supplied to a positional argument or option.
    struct ValueDefinition
    {
        ValueType type = ValueType::String; ///< How to interpret the input.

        /// Accepted spellings for an enumeration, in help listing order.
        std::vector<std::string> allowed_values{};
    };
}
