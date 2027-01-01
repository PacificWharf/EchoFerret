/**
 * @file
 * @brief Defines the storage type for a converted CLI argument.
 */
#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace cli_parser
{
    /// A single converted value. Strings and enumerations both store their original text.
    using ArgumentValue = std::variant<
        std::string,
        std::int64_t,
        std::uint64_t,
        double,
        bool
    >;
}
