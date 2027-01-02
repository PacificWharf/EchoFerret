/**
 * @file
 * @brief Converts comma-separated option values in input order.
 */
#include "collection_conversion.hpp"

#include "argument_conversion.hpp"

#include <unordered_set>
#include <utility>

namespace cli_parser
{
    namespace
    {
        /**
         * @brief Trims ASCII whitespace at both ends of an element.
         * @param[in] element Text between collection separators.
         * @return A view into the original text, empty if no non-whitespace remains.
         */
        std::string_view trim_element(std::string_view element)
        {
            constexpr std::string_view whitespace = " \t\n\r\f\v";
            const auto first = element.find_first_not_of(whitespace);
            if (first == std::string_view::npos)
            {
                return {};
            }

            const auto last = element.find_last_not_of(whitespace);
            return element.substr(first, last - first + 1);
        }
    }

    CollectionConversionResult convert_collection_value(
        const ValueDefinition& definition,
        std::string_view input
    )
    {
        std::vector<ArgumentValue> values;
        std::unordered_set<ArgumentValue> seen;

        // Always process the remaining text, even when a trailing comma leaves it empty.
        while (true)
        {
            const auto comma = input.find(',');
            const auto element = trim_element(input.substr(0, comma));
            const auto index = values.size();
            if (element.empty())
            {
                return CollectionConversionError{
                    .code = ParseErrorCode::EmptyCollectionElement,
                    .element_index = index
                };
            }

            auto value = convert_argument_value(definition, element);
            if (!value)
            {
                return CollectionConversionError{
                    .code = ParseErrorCode::InvalidOptionValue,
                    .element_index = index
                };
            }

            // Compare after conversion so spellings such as 42 and 0042 count as equal.
            if (!seen.insert(*value).second)
            {
                return CollectionConversionError{
                    .code = ParseErrorCode::DuplicateCollectionElement,
                    .element_index = index
                };
            }
            values.push_back(std::move(*value));

            if (comma == std::string_view::npos)
            {
                return values;
            }
            input.remove_prefix(comma + 1);
        }
    }
}
