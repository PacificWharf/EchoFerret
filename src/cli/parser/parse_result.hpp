/**
 * @file
 * @brief Defines the result type for command parsing.
 */
#pragma once

#include "parse_error.hpp"
#include "parsed_command.hpp"

#include <variant>

namespace cli_parser
{
    /// A successfully parsed command or the first error encountered.
    using ParseResult = std::variant<ParsedCommand, ParseError>;
}
