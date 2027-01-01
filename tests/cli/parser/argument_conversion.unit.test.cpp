#include "argument_conversion.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace
{
    using cli_parser::ArgumentDefinition;
    using cli_parser::ArgumentType;
    using cli_parser::ArgumentValue;
    using cli_parser::convert_argument_value;

    /// Supplies one input whose original text must survive string conversion.
    class StringConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(StringConversionTest, PreservesExactText)
    {
        const ArgumentDefinition definition{.name = "value", .type = ArgumentType::String};
        const auto& input = GetParam();
        const std::optional<ArgumentValue> expected{input};

        const auto actual = convert_argument_value(definition, input);

        EXPECT_EQ(expected, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        StringInputs,
        StringConversionTest,
        ::testing::Values(
            "hello",
            "",
            " ",
            " true ",
            "MiXeD",
            "Reports, 2026.csv",
            "café",
            "0042",
            "false"
        )
    );

    TEST(StringConversionTest, CopiesOnlyTheSuppliedView)
    {
        const ArgumentDefinition definition{.name = "value", .type = ArgumentType::String};
        std::string text = "hello world";

        // The view ends after "hello". Reading input.data() until the null
        // terminator would also copy " world" beyond the view's five characters.
        const std::string_view input{text.data(), 5};
        const std::optional<ArgumentValue> expected{std::string{"hello"}};

        const auto actual = convert_argument_value(definition, input);

        // Changing the original text makes the view read "Hello". The converted
        // value must still contain its own copy of "hello".
        text[0] = 'H';

        EXPECT_EQ(expected, actual);
    }

    TEST(BooleanConversionTest, ConvertsLowercaseTrue)
    {
        const ArgumentDefinition definition{.name = "value", .type = ArgumentType::Boolean};
        const std::optional<ArgumentValue> expected{true};

        const auto actual = convert_argument_value(definition, "true");

        EXPECT_EQ(expected, actual);
    }

    TEST(BooleanConversionTest, ConvertsLowercaseFalse)
    {
        const ArgumentDefinition definition{.name = "value", .type = ArgumentType::Boolean};
        const std::optional<ArgumentValue> expected{false};

        const auto actual = convert_argument_value(definition, "false");

        EXPECT_EQ(expected, actual);
    }

    /// Supplies one input that must fail exact Boolean matching.
    class InvalidBooleanConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidBooleanConversionTest, RejectsInput)
    {
        const ArgumentDefinition definition{.name = "value", .type = ArgumentType::Boolean};

        const auto actual = convert_argument_value(definition, GetParam());

        EXPECT_EQ(std::nullopt, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        BooleanInputs,
        InvalidBooleanConversionTest,
        ::testing::Values(
            "",
            "True",
            "FALSE",
            "1",
            "0",
            "yes",
            "no",
            " true ",
            " true",
            "false ",
            "tru",
            "falsehood"
        )
    );

    /// Shared choices for testing exact enumeration matches.
    const ArgumentDefinition enumeration_definition{
        .name = "value",
        .type = ArgumentType::Enumeration,
        .allowed_values = {"json", "JSON", " text ", "read/write", "a,b", "0042", "false"}
    };

    /// Supplies each declared spelling as a separate input.
    class EnumerationConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(EnumerationConversionTest, PreservesDeclaredValueAsString)
    {
        const auto& input = GetParam();
        const std::optional<ArgumentValue> expected{input};

        const auto actual = convert_argument_value(enumeration_definition, input);

        EXPECT_EQ(expected, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        EnumerationInputs,
        EnumerationConversionTest,
        ::testing::ValuesIn(enumeration_definition.allowed_values)
    );

    /// Supplies inputs that do not exactly match any declared value.
    class InvalidEnumerationConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidEnumerationConversionTest, RejectsUndeclaredValue)
    {
        const auto actual = convert_argument_value(enumeration_definition, GetParam());

        EXPECT_EQ(std::nullopt, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        EnumerationInputs,
        InvalidEnumerationConversionTest,
        ::testing::Values(
            "",
            "yaml",
            "Json",
            " json",
            "json ",
            "text",
            "jso",
            "jsonl",
            "write",
            "json,JSON"
        )
    );

    /// Shared definition for signed 64-bit decimal conversion.
    const ArgumentDefinition integer_definition{.name = "value", .type = ArgumentType::Integer};

    TEST(IntegerConversionTest, ConvertsPositiveInteger)
    {
        const std::optional<ArgumentValue> expected{std::int64_t{42}};

        const auto actual = convert_argument_value(integer_definition, "42");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, ConvertsNegativeInteger)
    {
        const std::optional<ArgumentValue> expected{std::int64_t{-42}};

        const auto actual = convert_argument_value(integer_definition, "-42");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, ConvertsZero)
    {
        const std::optional<ArgumentValue> expected{std::int64_t{0}};

        const auto actual = convert_argument_value(integer_definition, "0");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, ConvertsNegativeZeroToZero)
    {
        const std::optional<ArgumentValue> expected{std::int64_t{0}};

        const auto actual = convert_argument_value(integer_definition, "-0");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, TreatsLeadingZerosAsDecimal)
    {
        const std::optional<ArgumentValue> expected{std::int64_t{42}};

        const auto actual = convert_argument_value(integer_definition, "0042");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, ConvertsOnlyDigitsWithinTheSuppliedView)
    {
        // The third digit is in the underlying string but outside the input token.
        const std::string_view input{"427", 2};
        const std::optional<ArgumentValue> expected{std::int64_t{42}};

        const auto actual = convert_argument_value(integer_definition, input);

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, AcceptsMinimumInteger)
    {
        const std::optional<ArgumentValue> expected{std::numeric_limits<std::int64_t>::min()};

        const auto actual = convert_argument_value(integer_definition, "-9223372036854775808");

        EXPECT_EQ(expected, actual);
    }

    TEST(IntegerConversionTest, AcceptsMaximumInteger)
    {
        const std::optional<ArgumentValue> expected{std::numeric_limits<std::int64_t>::max()};

        const auto actual = convert_argument_value(integer_definition, "9223372036854775807");

        EXPECT_EQ(expected, actual);
    }

    /// Supplies malformed or out-of-range signed integers.
    class InvalidIntegerConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidIntegerConversionTest, RejectsInput)
    {
        const auto actual = convert_argument_value(integer_definition, GetParam());

        EXPECT_EQ(std::nullopt, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        IntegerInputs,
        InvalidIntegerConversionTest,
        ::testing::Values(
            "",
            "-",
            "--42",
            "+42",
            " 42",
            "42 ",
            "4 2",
            "42.5",
            "1e6",
            "0xFF",
            "abc",
            "42abc",
            "-9223372036854775809", // One below the signed 64-bit minimum.
            "9223372036854775808"   // One above the signed 64-bit maximum.
        )
    );

    /// Shared definition for unsigned 64-bit decimal conversion.
    const ArgumentDefinition unsigned_integer_definition{
        .name = "value",
        .type = ArgumentType::UnsignedInteger
    };

    TEST(UnsignedIntegerConversionTest, ConvertsPositiveInteger)
    {
        const std::optional<ArgumentValue> expected{std::uint64_t{42}};

        const auto actual = convert_argument_value(unsigned_integer_definition, "42");

        EXPECT_EQ(expected, actual);
    }

    TEST(UnsignedIntegerConversionTest, AcceptsZero)
    {
        const std::optional<ArgumentValue> expected{std::uint64_t{0}};

        const auto actual = convert_argument_value(unsigned_integer_definition, "0");

        EXPECT_EQ(expected, actual);
    }

    TEST(UnsignedIntegerConversionTest, TreatsLeadingZerosAsDecimal)
    {
        const std::optional<ArgumentValue> expected{std::uint64_t{42}};

        const auto actual = convert_argument_value(unsigned_integer_definition, "0042");

        EXPECT_EQ(expected, actual);
    }

    TEST(UnsignedIntegerConversionTest, ConvertsOnlyDigitsWithinTheSuppliedView)
    {
        // Only the first two digits belong to the input token.
        const std::string_view input{"427", 2};
        const std::optional<ArgumentValue> expected{std::uint64_t{42}};

        const auto actual = convert_argument_value(unsigned_integer_definition, input);

        EXPECT_EQ(expected, actual);
    }

    TEST(UnsignedIntegerConversionTest, AcceptsFirstValueAboveSignedMaximum)
    {
        // The ULL suffix lets the compiler represent this literal as an unsigned long long.
        const std::optional<ArgumentValue> expected{std::uint64_t{9223372036854775808ULL}};

        const auto actual = convert_argument_value(
            unsigned_integer_definition, "9223372036854775808"
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(UnsignedIntegerConversionTest, AcceptsMaximumUnsignedInteger)
    {
        const std::optional<ArgumentValue> expected{std::numeric_limits<std::uint64_t>::max()};

        const auto actual = convert_argument_value(
            unsigned_integer_definition, "18446744073709551615"
        );

        EXPECT_EQ(expected, actual);
    }

    /// Supplies malformed or out-of-range unsigned integers.
    class InvalidUnsignedIntegerConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidUnsignedIntegerConversionTest, RejectsInput)
    {
        const auto actual = convert_argument_value(unsigned_integer_definition, GetParam());

        EXPECT_EQ(std::nullopt, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        UnsignedIntegerInputs,
        InvalidUnsignedIntegerConversionTest,
        ::testing::Values(
            "",
            "-",
            "+",
            "-0",
            "+0",
            "-42",
            "+42",
            " 42",
            "42 ",
            "4 2",
            "42.5",
            "1e6",
            "0xFF",
            "abc",
            "42abc",
            "18446744073709551616" // One above the unsigned 64-bit maximum.
        )
    );

    /// Float arguments use double-precision storage, even for whole numbers.
    const ArgumentDefinition float_definition{.name = "value", .type = ArgumentType::Float};

    TEST(FloatConversionTest, ConvertsWholeNumberToDouble)
    {
        const std::optional<ArgumentValue> expected{42.0};

        const auto actual = convert_argument_value(float_definition, "42");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsZero)
    {
        const std::optional<ArgumentValue> expected{0.0};

        const auto actual = convert_argument_value(float_definition, "0");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, ConvertsDecimalWithLeadingZeros)
    {
        const std::optional<ArgumentValue> expected{42.25};

        const auto actual = convert_argument_value(float_definition, "0042.25");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, ConvertsNegativeFraction)
    {
        const std::optional<ArgumentValue> expected{-0.5};

        const auto actual = convert_argument_value(float_definition, "-0.5");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, ConvertsScientificNotation)
    {
        const std::optional<ArgumentValue> expected{1000000.0};

        const auto actual = convert_argument_value(float_definition, "1e6");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsPositiveExponentSign)
    {
        // A plus sign is valid inside the exponent even though a leading plus is invalid.
        const std::optional<ArgumentValue> expected{125.0};

        const auto actual = convert_argument_value(float_definition, "1.25e+2");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsUppercaseExponentWithNegativeSign)
    {
        const std::optional<ArgumentValue> expected{0.125};

        const auto actual = convert_argument_value(float_definition, "125E-3");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, ConvertsOnlyTheSuppliedView)
    {
        // The exponent lies outside the view, so the input is "1.5".
        const std::string_view input{"1.5e2", 3};
        const std::optional<ArgumentValue> expected{1.5};

        const auto actual = convert_argument_value(float_definition, input);

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsLargestFiniteDouble)
    {
        const std::optional<ArgumentValue> expected{std::numeric_limits<double>::max()};

        const auto actual = convert_argument_value(float_definition, "1.7976931348623157e308");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsMostNegativeFiniteDouble)
    {
        // For floating-point types, lowest() is the most negative finite value.
        const std::optional<ArgumentValue> expected{std::numeric_limits<double>::lowest()};

        const auto actual = convert_argument_value(float_definition, "-1.7976931348623157e308");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsSmallestPositiveNormalDouble)
    {
        const std::optional<ArgumentValue> expected{std::numeric_limits<double>::min()};

        const auto actual = convert_argument_value(float_definition, "2.2250738585072014e-308");

        EXPECT_EQ(expected, actual);
    }

    TEST(FloatConversionTest, AcceptsSmallestPositiveSubnormalDouble)
    {
        // Subnormal values fill the gap between zero and the smallest normal double.
        const std::optional<ArgumentValue> expected{std::numeric_limits<double>::denorm_min()};

        const auto actual = convert_argument_value(float_definition, "4.9406564584124654e-324");

        EXPECT_EQ(expected, actual);
    }

    /// Supplies malformed, out-of-range or non-finite floating-point inputs.
    class InvalidFloatConversionTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidFloatConversionTest, RejectsInput)
    {
        const auto actual = convert_argument_value(float_definition, GetParam());

        EXPECT_EQ(std::nullopt, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        FloatInputs,
        InvalidFloatConversionTest,
        ::testing::Values(
            "",
            "-",
            ".",
            "+1.5",
            " 1.5",
            "1.5 ",
            "1 5",
            "1,5",
            "1.2.3",
            "1.5abc",
            "abc",
            "0x1.8p2",
            "e3",
            "1e",
            "1e+",
            "1e-",
            "1e309",  // Overflow beyond the largest finite double.
            "-1e309",
            "1e-400", // Underflow to zero.
            "-1e-400",
            "NaN",
            "nan",
            "-nan",
            "inf",
            "-inf",
            "Infinity",
            "-Infinity"
        )
    );
}
