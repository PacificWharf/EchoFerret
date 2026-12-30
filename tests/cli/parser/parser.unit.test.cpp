#include "parser.hpp"

#include <gtest/gtest.h>
#include <vector>

namespace
{
    using cli_parser::CommandDefinition;
    using cli_parser::parse;
    using cli_parser::ParseError;
    using cli_parser::ParseErrorCode;
    using cli_parser::ParseResult;
    using cli_parser::ParsedCommand;

    /// Test-only command hierarchy shared by the command recognition tests.
    const std::vector<CommandDefinition> commands{
        {.name = "version", .summary = "Display the version."},
        {
            .name = "policies",
            .summary = "Manage policies.",
            .subcommands = {
                {.name = "show", .summary = "Show a policy."},
                {.name = "validate", .summary = "Validate a policy."},
                {
                    .name = "exclusions",
                    .summary = "Manage exclusions.",
                    .subcommands = {
                        {.name = "add", .summary = "Add an exclusion."}
                    }
                }
            }
        }
    };

    TEST(ParserTest, ReturnsEmptyPathForNoArguments)
    {
        const ParseResult expected = ParsedCommand{.command_path = {}};
        const auto actual = parse(commands, {});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RecognizesTopLevelCommand)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"version"}};
        const auto actual = parse(commands, {"version"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, AcceptsGroupWithoutSubcommand)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"policies"}};
        const auto actual = parse(commands, {"policies"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RecognizesSubcommand)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"policies", "show"}};
        const auto actual = parse(commands, {"policies", "show"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RecognizesSiblingSubcommand)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"policies", "validate"}};
        const auto actual = parse(commands, {"policies", "validate"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, PreservesEveryLevelOfNestedCommand)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "exclusions", "add"}
        };
        const auto actual = parse(commands, {"policies", "exclusions", "add"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RejectsUnknownCommand)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownCommand,
            .argument_index = 0
        };
        const auto actual = parse(commands, {"unknown"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RejectsCommandAbsentFromSuppliedRegistry)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownCommand,
            .argument_index = 0
        };
        const auto actual = parse({}, {"version"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, MatchesCommandNamesCaseSensitively)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownCommand,
            .argument_index = 0
        };
        const auto actual = parse(commands, {"Version"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RejectsUnknownSubcommand)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownSubcommand,
            .argument_index = 1
        };
        const auto actual = parse(commands, {"policies", "unknown"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, MatchesSubcommandNamesCaseSensitively)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownSubcommand,
            .argument_index = 1
        };
        const auto actual = parse(commands, {"policies", "Show"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RejectsSubcommandFromAnotherGroupAtFirstInvalidArgument)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownSubcommand,
            .argument_index = 2
        };
        const auto actual = parse(commands, {"policies", "exclusions", "show", "extra"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ParserTest, RejectsExtraArgumentAfterExecutableCommand)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 1
        };
        const auto actual = parse(commands, {"version", "extra"});

        EXPECT_EQ(expected, actual);
    }
}
