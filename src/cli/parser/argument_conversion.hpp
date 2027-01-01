/**
 * @file
 * @brief Declares conversion of individual CLI argument values.
 */
#pragma once

#include "argument_definition.hpp"
#include "argument_value.hpp"

#include <optional>
#include <string_view>

namespace cli_parser
{
    /**
     * @brief Converts one complete input token to its declared type.
     *
     * @param[in] definition Supplies the type and any allowed enumeration values.
     * @param[in] input Original text of the supplied argument.
     * @return The converted value or std::nullopt if conversion fails.
     *
     * @note The input must remain valid throughout the call. The result owns its data.
     */
    [[nodiscard]] std::optional<ArgumentValue> convert_argument_value(
        const ArgumentDefinition& definition,
        std::string_view input
    );
}
