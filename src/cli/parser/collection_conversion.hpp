/**
 * @file
 * @brief Declares conversion of comma-separated option values.
 */
#pragma once

#include "argument_value.hpp"
#include "parse_error.hpp"
#include "value_definition.hpp"

#include <cstddef>
#include <string_view>
#include <variant>
#include <vector>

namespace cli_parser
{
    /// Identifies the first failing element within a collection value.
    struct CollectionConversionError
    {
        ParseErrorCode code; ///< Empty, invalid or duplicate element.
        std::size_t element_index; ///< Zero-based position, counting empty elements.

        /**
         * @brief Compares two collection conversion errors.
         * @param[in] other The error to compare against.
         * @return True if the error code and element index match.
         */
        bool operator==(const CollectionConversionError& other) const = default;
    };

    /// All converted elements in input order or the first conversion error.
    using CollectionConversionResult =
        std::variant<std::vector<ArgumentValue>, CollectionConversionError>;

    /**
     * @brief Splits a collection value on commas and converts each trimmed element.
     *
     * @param[in] definition Element type and allowed values from a validated collection option.
     * @param[in] input One complete value token.
     * @return The ordered values or the index and cause of the first failure.
     *
     * @note Duplicate detection compares typed values. The result owns its data.
     */
    [[nodiscard]] CollectionConversionResult convert_collection_value(
        const ValueDefinition& definition,
        std::string_view input
    );
}
