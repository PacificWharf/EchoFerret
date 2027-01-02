#include "collection_conversion.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using cli_parser::ArgumentValue;
    using cli_parser::CollectionConversionError;
    using cli_parser::CollectionConversionResult;
    using cli_parser::convert_collection_value;
    using cli_parser::ParseErrorCode;
    using cli_parser::ValueDefinition;
    using cli_parser::ValueType;

    TEST(CollectionConversionTest, PreservesOneFalseElement)
    {
        const ValueDefinition definition{.type = ValueType::Boolean};
        const CollectionConversionResult expected = std::vector<ArgumentValue>{false};

        const auto actual = convert_collection_value(definition, " false ");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, TrimsEachElementAndKeepsInputOrder)
    {
        const ValueDefinition definition{.type = ValueType::Integer};
        const CollectionConversionResult expected = std::vector<ArgumentValue>{
            std::int64_t{42}, std::int64_t{-3}, std::int64_t{0}
        };

        const auto actual = convert_collection_value(definition, "\t0042 ,\n-3\r,\f0\v");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, OwnsEnumerationTextWithinTheSuppliedView)
    {
        const ValueDefinition definition{
            .type = ValueType::Enumeration,
            .allowed_values = {"low", "very high"}
        };
        std::string text = "very high, low,extra";
        const std::string_view input{text.data(), text.find(",extra")};
        const CollectionConversionResult expected = std::vector<ArgumentValue>{
            std::string{"very high"}, std::string{"low"}
        };

        const auto actual = convert_collection_value(definition, input);
        text[0] = 'V';

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, TreatsAnEmptyTokenAsOneEmptyElement)
    {
        const ValueDefinition definition{.type = ValueType::Integer};
        const CollectionConversionResult expected = CollectionConversionError{
            .code = ParseErrorCode::EmptyCollectionElement,
            .element_index = 0
        };

        const auto actual = convert_collection_value(definition, "");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, CountsTheEmptyElementAfterATrailingComma)
    {
        const ValueDefinition definition{.type = ValueType::UnsignedInteger};
        const CollectionConversionResult expected = CollectionConversionError{
            .code = ParseErrorCode::EmptyCollectionElement,
            .element_index = 2
        };

        const auto actual = convert_collection_value(definition, "7,8,");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, ReportsOverflowBeforeALaterEmptyElement)
    {
        const ValueDefinition definition{.type = ValueType::UnsignedInteger};
        const CollectionConversionResult expected = CollectionConversionError{
            .code = ParseErrorCode::InvalidOptionValue,
            .element_index = 1
        };

        const auto actual = convert_collection_value(definition, "1,18446744073709551616,");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, ReportsTypedDuplicateBeforeALaterInvalidElement)
    {
        const ValueDefinition definition{.type = ValueType::Integer};
        const CollectionConversionResult expected = CollectionConversionError{
            .code = ParseErrorCode::DuplicateCollectionElement,
            .element_index = 2
        };

        const auto actual = convert_collection_value(definition, "42,-1,0042,bad");

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionConversionTest, TreatsPositiveAndNegativeZeroAsEqual)
    {
        const ValueDefinition definition{.type = ValueType::Float};
        const CollectionConversionResult expected = CollectionConversionError{
            .code = ParseErrorCode::DuplicateCollectionElement,
            .element_index = 1
        };

        const auto actual = convert_collection_value(definition, "-0.0,0");

        EXPECT_EQ(expected, actual);
    }
}
