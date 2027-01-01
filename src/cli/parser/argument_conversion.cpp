/**
 * @file
 * @brief Converts individual CLI argument values.
 */
#include "argument_conversion.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string>
#include <system_error>
#include <type_traits>

namespace cli_parser
{
    namespace
    {
        /**
         * @brief Converts a complete decimal token to an integer or finite floating-point value.
         * @tparam Number The destination type determines the accepted syntax and range.
         * @param[in] input Original text of the supplied argument.
         * @return The typed number or std::nullopt for invalid or out-of-range input.
         */
        template <typename Number>
        std::optional<ArgumentValue> convert_number(std::string_view input)
        {
            if (input.empty())
            {
                return std::nullopt;
            }

            Number value{};

            // Adding the view's length to its start gives the address one past
            // its last character. The view can end before the underlying string does.
            const char* end = input.data() + input.size();

            // from_chars writes to value by reference. Its type selects the overload.
            // Integers default to base 10, and unsigned integers reject both signs.
            // Floating-point values allow decimal and scientific notation.
            const auto result = std::from_chars(input.data(), end, value);

            // std::errc{} means success. An out-of-range number can consume every
            // digit and still set an error. Conversely, "42abc" parses successfully
            // as 42 but leaves result.ptr at 'a', the first unconsumed character.
            if (result.ec != std::errc{} || result.ptr != end)
            {
                return std::nullopt;
            }

            // from_chars accepts NaN and infinity. Only floating-point types need this check.
            if constexpr (std::is_floating_point_v<Number>)
            {
                if (!std::isfinite(value))
                {
                    return std::nullopt;
                }
            }

            return value;
        }
    }

    std::optional<ArgumentValue> convert_argument_value(
        const ArgumentDefinition& definition,
        std::string_view input
    )
    {
        if (definition.type == ArgumentType::String)
        {
            return std::string{input};
        }

        if (definition.type == ArgumentType::Boolean)
        {
            if (input == "true")
            {
                return true;
            }

            if (input == "false")
            {
                return false;
            }

            return std::nullopt;
        }

        if (definition.type == ArgumentType::Enumeration)
        {
            const auto& values = definition.allowed_values;
            if (std::ranges::find(values, input) == values.end())
            {
                return std::nullopt;
            }

            return std::string{input};
        }

        if (definition.type == ArgumentType::Integer)
        {
            return convert_number<std::int64_t>(input);
        }

        if (definition.type == ArgumentType::UnsignedInteger)
        {
            return convert_number<std::uint64_t>(input);
        }

        if (definition.type == ArgumentType::Float)
        {
            return convert_number<double>(input);
        }

        return std::nullopt;
    }
}
