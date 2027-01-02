#include "parser.hpp"

#include <gtest/gtest.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace
{
    using cli_parser::CommandDefinition;
    using cli_parser::OptionKind;
    using cli_parser::parse;
    using cli_parser::ParseError;
    using cli_parser::ParseErrorCode;
    using cli_parser::ParseResult;
    using cli_parser::ParsedCommand;
    using cli_parser::ValueDefinition;
    using cli_parser::ValueType;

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

    /// Test-only commands for positional parsing, independent of the recognition tests.
    const std::vector<CommandDefinition> positional_commands{
        {
            .name = "policies",
            .summary = "Manage policies.",
            .subcommands = {
                {
                    .name = "show",
                    .summary = "Show a policy.",
                    .arguments = {
                        {
                            .name = "id",
                            .summary = "Policy identifier.",
                            .value = {.type = ValueType::UnsignedInteger}
                        }
                    }
                },
                {
                    .name = "exclusions",
                    .summary = "Manage exclusions.",
                    .subcommands = {
                        {
                            .name = "add",
                            .summary = "Exclude a path from a policy.",
                            .arguments = {
                                {.name = "id", .value = {.type = ValueType::UnsignedInteger}},
                                {.name = "path"}
                            }
                        }
                    }
                }
            }
        },
        {
            .name = "compare",
            .summary = "Compare two snapshots.",
            .arguments = {{.name = "source"}, {.name = "destination"}}
        },
        {
            .name = "list",
            .summary = "List a page of results.",
            .arguments = {
                {
                    .name = "offset",
                    .required = false,
                    .value = {.type = ValueType::UnsignedInteger}
                },
                {
                    .name = "limit",
                    .required = false,
                    .value = {.type = ValueType::UnsignedInteger}
                }
            }
        },
        {
            .name = "export",
            .summary = "Export a report.",
            .arguments = {
                {.name = "path"},
                {
                    .name = "format",
                    .required = false,
                    .value = {.type = ValueType::Enumeration, .allowed_values = {"json", "csv"}}
                },
                {
                    .name = "include-details",
                    .required = false,
                    .value = {.type = ValueType::Boolean}
                }
            }
        },
        {
            .name = "adjust",
            .summary = "Adjust a reading.",
            .arguments = {
                {.name = "offset", .value = {.type = ValueType::Integer}},
                {.name = "scale", .value = {.type = ValueType::Float}}
            }
        }
    };

    TEST(PositionalArgumentTest, ParsesSingleRequiredArgument)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "show"},
            .positional_arguments = {{"id", std::uint64_t{20}}}
        };
        const auto actual = parse(positional_commands, {"policies", "show", "20"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AssignsRequiredValuesInDeclarationOrder)
    {
        // The map sorts destination before source, but source consumes the first value.
        const ParseResult expected = ParsedCommand{
            .command_path = {"compare"},
            .positional_arguments = {
                {"source", std::string{"before"}},
                {"destination", std::string{"after"}}
            }
        };
        const auto actual = parse(positional_commands, {"compare", "before", "after"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AcceptsAllOptionalArguments)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .positional_arguments = {
                {"offset", std::uint64_t{10}},
                {"limit", std::uint64_t{25}}
            }
        };
        const auto actual = parse(positional_commands, {"list", "10", "25"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AllowsAllOptionalArgumentsToBeOmitted)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .positional_arguments = {}
        };
        const auto actual = parse(positional_commands, {"list"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AssignsSingleValueToFirstOptionalArgument)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .positional_arguments = {{"offset", std::uint64_t{0}}}
        };
        const auto actual = parse(positional_commands, {"list", "0"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AcceptsRequiredArgumentWithoutTrailingOptionalArguments)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"export"},
            .positional_arguments = {{"path", std::string{"report.csv"}}}
        };
        const auto actual = parse(positional_commands, {"export", "report.csv"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, OmitsOnlyTheUnsuppliedTrailingArgument)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"export"},
            .positional_arguments = {
                {"path", std::string{"report.csv"}},
                {"format", std::string{"csv"}}
            }
        };
        const auto actual = parse(positional_commands, {"export", "report.csv", "csv"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, PreservesMixedTypesIncludingExplicitFalse)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"export"},
            .positional_arguments = {
                {"path", std::string{"Reports, 2026.json"}},
                {"format", std::string{"json"}},
                {"include-details", false}
            }
        };
        const auto actual = parse(
            positional_commands, {"export", "Reports, 2026.json", "json", "false"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, AcceptsNegativeIntegerAndFloatingPointValues)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"adjust"},
            .positional_arguments = {
                {"offset", std::int64_t{-10}},
                {"scale", -0.5}
            }
        };
        const auto actual = parse(positional_commands, {"adjust", "-10", "-0.5"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ParsesArgumentsAfterTheFullNestedCommandPath)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "exclusions", "add"},
            .positional_arguments = {
                {"id", std::uint64_t{20}},
                {"path", std::string{"/var/log/example"}}
            }
        };
        const auto actual = parse(
            positional_commands, {"policies", "exclusions", "add", "20", "/var/log/example"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsFirstMissingRequiredArgument)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "source"
        };
        const auto actual = parse(positional_commands, {"compare"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsMissingArgumentAfterAValidValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "destination"
        };
        const auto actual = parse(positional_commands, {"compare", "before"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsMissingRequiredArgumentBeforeAnOption)
    {
        // The option ends positional input. The missing value has no input index.
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "destination"
        };
        const auto actual = parse(positional_commands, {"compare", "before", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsAnEmptyNumericTokenAsInvalid)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 2,
            .argument_name = "id",
            .expected_type = ValueType::UnsignedInteger
        };
        const auto actual = parse(positional_commands, {"policies", "show", ""});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsInvalidValueAfterAValidArgument)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 2,
            .argument_name = "scale",
            .expected_type = ValueType::Float
        };
        const auto actual = parse(positional_commands, {"adjust", "-10", "large"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, CountsTheFullNestedCommandPathInTheErrorIndex)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 3,
            .argument_name = "id",
            .expected_type = ValueType::UnsignedInteger
        };
        const auto actual = parse(
            positional_commands, {"policies", "exclusions", "add", "-1", "/var/log/example"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, DoesNotSkipAnInvalidOptionalArgument)
    {
        // "true" would fit include-details, but it occupies the format position.
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 2,
            .argument_name = "format",
            .expected_type = ValueType::Enumeration
        };
        const auto actual = parse(positional_commands, {"export", "report.csv", "true"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, RejectsAnInvalidTrailingOptionalArgument)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 3,
            .argument_name = "include-details",
            .expected_type = ValueType::Boolean
        };
        const auto actual = parse(positional_commands, {"export", "report.csv", "csv", "yes"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsOnlyTheFirstInvalidValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 1,
            .argument_name = "offset",
            .expected_type = ValueType::Integer
        };
        const auto actual = parse(positional_commands, {"adjust", "bad-offset", "bad-scale"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsInvalidValueBeforeALaterMissingArgument)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidArgumentValue,
            .argument_index = 1,
            .argument_name = "offset",
            .expected_type = ValueType::Integer
        };
        const auto actual = parse(positional_commands, {"adjust", "bad-offset"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, ReportsFirstExtraValueAfterRequiredArguments)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 3
        };
        const auto actual = parse(positional_commands, {"policies", "show", "20", "21", "22"});

        EXPECT_EQ(expected, actual);
    }

    TEST(PositionalArgumentTest, RejectsExtraValueAfterAllOptionalArguments)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 3
        };
        const auto actual = parse(positional_commands, {"list", "10", "25", "50"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, DoesNotConsumeAnOptionAsARequiredString)
    {
        // Neither the option nor the following token can supply the missing path.
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "path"
        };
        const auto actual = parse(positional_commands, {"export", "--format", "json"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, StopsAtABareDoubleHyphen)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "path"
        };
        const auto actual = parse(positional_commands, {"export", "--", "report.csv"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, ChecksForAnOptionBeforeNumericConversion)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "id"
        };
        const auto actual = parse(positional_commands, {"policies", "show", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, PreservesDoubleHyphensInsideAString)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"export"},
            .positional_arguments = {{"path", std::string{"report--final.csv"}}}
        };
        const auto actual = parse(positional_commands, {"export", "report--final.csv"});

        EXPECT_EQ(expected, actual);
    }

    // These commands declare no options. A well-formed option still ends positional input.
    TEST(OptionBoundaryTest, ReportsUnknownOptionBeforeAnyOptionalArguments)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownOption,
            .argument_index = 1
        };
        const auto actual = parse(positional_commands, {"list", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, StopsBetweenOptionalArguments)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownOption,
            .argument_index = 2
        };
        const auto actual = parse(positional_commands, {"list", "10", "--verbose", "25"});

        EXPECT_EQ(expected, actual);
    }

    TEST(OptionBoundaryTest, ReportsFirstUnknownOptionAfterAllPositionalArguments)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownOption,
            .argument_index = 3
        };
        const auto actual = parse(
            positional_commands, {"policies", "show", "20", "--format", "json", "--verbose"}
        );

        EXPECT_EQ(expected, actual);
    }

    /// Test-only commands with flags scoped to individual executable commands.
    const std::vector<CommandDefinition> flag_commands{
        {
            .name = "status",
            .summary = "Report status.",
            .options = {{.name = "verbose"}, {.name = "no-output"}}
        },
        {
            .name = "policies",
            .summary = "Manage policies.",
            .subcommands = {
                {
                    .name = "show",
                    .summary = "Show a policy.",
                    .arguments = {
                        {.name = "id", .value = {.type = ValueType::UnsignedInteger}},
                        {.name = "field", .required = false}
                    },
                    .options = {{.name = "verbose"}}
                },
                {
                    .name = "list",
                    .summary = "List policies.",
                    .options = {{.name = "include-disabled"}}
                }
            }
        }
    };

    TEST(FlagParsingTest, LeavesOmittedFlagsAbsent)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"status"}};
        const auto actual = parse(flag_commands, {"status"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, PreservesTheNoPrefixWithoutAssigningABoolean)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"status"},
            .flags = {"no-output"}
        };
        const auto actual = parse(flag_commands, {"status", "--no-output"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, RecordsTheSameFlagsInEitherOrder)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"status"},
            .flags = {"verbose", "no-output"}
        };

        EXPECT_EQ(expected, parse(flag_commands, {"status", "--verbose", "--no-output"}));
        EXPECT_EQ(expected, parse(flag_commands, {"status", "--no-output", "--verbose"}));
    }

    TEST(FlagParsingTest, AllowsAFlagInPlaceOfAnOmittedOptionalArgument)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "show"},
            .positional_arguments = {{"id", std::uint64_t{20}}},
            .flags = {"verbose"}
        };
        const auto actual = parse(flag_commands, {"policies", "show", "20", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, AcceptsAFlagAfterAllPositionalArguments)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "show"},
            .positional_arguments = {{"id", std::uint64_t{20}}, {"field", std::string{"name"}}},
            .flags = {"verbose"}
        };
        const auto actual = parse(flag_commands, {"policies", "show", "20", "name", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, ReportsMissingRequiredArgumentBeforeARegisteredFlag)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingRequiredArgument,
            .argument_name = "id"
        };
        const auto actual = parse(flag_commands, {"policies", "show", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, RejectsAFlagBeforeTheSubcommand)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownSubcommand,
            .argument_index = 1
        };
        const auto actual = parse(flag_commands, {"policies", "--verbose", "show", "20"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, RejectsAFlagDeclaredOnlyOnASiblingCommand)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownOption,
            .argument_index = 3
        };
        const auto actual = parse(flag_commands, {"policies", "show", "20", "--include-disabled"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, ReportsTheFirstUnknownFlagAfterAValidFlag)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnknownOption,
            .argument_index = 2
        };
        const auto actual = parse(flag_commands, {"status", "--verbose", "--other", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, ReportsTheSecondOccurrenceEvenWithAnInterveningFlag)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 3,
            .option_name = "verbose"
        };
        const auto actual = parse(
            flag_commands, {"status", "--verbose", "--no-output", "--verbose", "--other"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, RejectsAnExplicitBooleanAfterAFlag)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 2
        };
        const auto actual = parse(flag_commands, {"status", "--verbose", "false"});

        EXPECT_EQ(expected, actual);
    }

    TEST(FlagParsingTest, DoesNotResumeOptionalArgumentsAfterAFlag)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 4
        };
        const auto actual = parse(flag_commands, {"policies", "show", "20", "--verbose", "name"});

        EXPECT_EQ(expected, actual);
    }

    /// Each input is malformed before the parser can look up a declared option.
    class InvalidFlagSyntaxTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidFlagSyntaxTest, ReportsTheMalformedTokenWithoutAnOptionName)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionSyntax,
            .argument_index = 1
        };
        const auto actual = parse(flag_commands, {"status", GetParam()});

        EXPECT_EQ(expected, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        FlagSyntax,
        InvalidFlagSyntaxTest,
        ::testing::Values("-v", "--", "---verbose", "--Verbose", "--no_output", "--verbose=true")
    );

    /// Test-only commands covering all six scalar types alongside flags and positionals.
    const std::vector<CommandDefinition> scalar_commands{
        {
            .name = "policies",
            .summary = "Manage policies.",
            .subcommands = {
                {
                    .name = "show",
                    .summary = "Show a policy.",
                    .arguments = {{.name = "id", .value = {.type = ValueType::UnsignedInteger}}},
                    .options = {
                        {.name = "verbose"},
                        {
                            .name = "format",
                            .kind = OptionKind::Scalar,
                            .value = ValueDefinition{
                                .type = ValueType::Enumeration,
                                .allowed_values = {"json", "csv"}
                            }
                        }
                    }
                }
            }
        },
        {
            .name = "list",
            .summary = "List results.",
            .arguments = {{.name = "filter", .required = false}},
            .options = {
                {.name = "verbose"},
                {.name = "output-file", .kind = OptionKind::Scalar, .value = ValueDefinition{}},
                {
                    .name = "limit",
                    .kind = OptionKind::Scalar,
                    .value = ValueDefinition{.type = ValueType::UnsignedInteger}
                },
                {
                    .name = "offset",
                    .kind = OptionKind::Scalar,
                    .value = ValueDefinition{.type = ValueType::Integer}
                },
                {
                    .name = "threshold",
                    .kind = OptionKind::Scalar,
                    .value = ValueDefinition{.type = ValueType::Float}
                },
                {
                    .name = "enabled",
                    .kind = OptionKind::Scalar,
                    .value = ValueDefinition{.type = ValueType::Boolean}
                }
            }
        }
    };

    TEST(ScalarOptionParsingTest, LeavesOmittedOptionsAbsent)
    {
        const ParseResult expected = ParsedCommand{.command_path = {"list"}};
        const auto actual = parse(scalar_commands, {"list"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, StoresExplicitFalseAlongsideAFlag)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .flags = {"verbose"},
            .scalar_options = {{"enabled", false}}
        };
        const auto actual = parse(scalar_commands, {"list", "--enabled", "false", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, AcceptsFlagsAndScalarsInEitherOrderAfterANestedCommand)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"policies", "show"},
            .positional_arguments = {{"id", std::uint64_t{20}}},
            .flags = {"verbose"},
            .scalar_options = {{"format", std::string{"json"}}}
        };
        const auto flag_first = parse(
            scalar_commands, {"policies", "show", "20", "--verbose", "--format", "json"}
        );
        const auto scalar_first = parse(
            scalar_commands, {"policies", "show", "20", "--format", "json", "--verbose"}
        );

        EXPECT_EQ(expected, flag_first);
        EXPECT_EQ(expected, scalar_first);
    }

    TEST(ScalarOptionParsingTest, ConvertsMultipleNumericOptionsByName)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .positional_arguments = {{"filter", std::string{"active"}}},
            .scalar_options = {
                {"offset", std::int64_t{-10}},
                {"threshold", -0.5},
                {"limit", std::uint64_t{25}}
            }
        };
        const auto actual = parse(scalar_commands, {
            "list", "active", "--offset", "-10", "--threshold", "-0.5", "--limit", "0025"
        });

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, PreservesCommasAndWhitespaceInAString)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .scalar_options = {{"output-file", std::string{" Reports, 2026.csv "}}}
        };
        const auto actual = parse(
            scalar_commands, {"list", "--output-file", " Reports, 2026.csv "}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, AcceptsAnExplicitEmptyString)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .scalar_options = {{"output-file", std::string{}}}
        };
        const auto actual = parse(scalar_commands, {"list", "--output-file", ""});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, AcceptsAStringBeginningWithASingleHyphen)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"list"},
            .scalar_options = {{"output-file", std::string{"-report.csv"}}}
        };
        const auto actual = parse(scalar_commands, {"list", "--output-file", "-report.csv"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsAMissingValueAtTheOptionToken)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingOptionValue,
            .argument_index = 2,
            .option_name = "limit"
        };
        const auto actual = parse(scalar_commands, {"list", "--verbose", "--limit"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, DoesNotConsumeAFlagAsAStringValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingOptionValue,
            .argument_index = 1,
            .option_name = "output-file"
        };
        const auto actual = parse(scalar_commands, {"list", "--output-file", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsMissingValueBeforeAnUnknownOption)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingOptionValue,
            .argument_index = 1,
            .option_name = "limit"
        };
        const auto actual = parse(scalar_commands, {"list", "--limit", "--unknown"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsCaseMismatchedEnumerationAtTheValueToken)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 5,
            .option_name = "format",
            .expected_type = ValueType::Enumeration
        };
        const auto actual = parse(
            scalar_commands, {"policies", "show", "20", "--verbose", "--format", "JSON"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsTheFirstInvalidValueBeforeALaterMissingValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 2,
            .option_name = "enabled",
            .expected_type = ValueType::Boolean
        };
        const auto actual = parse(scalar_commands, {"list", "--enabled", "yes", "--limit"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, RejectsRepeatedOptionsEvenWhenValuesMatch)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 4,
            .option_name = "limit"
        };
        const auto actual = parse(
            scalar_commands, {"list", "--limit", "10", "--verbose", "--limit", "10"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsDuplicateBeforeCheckingForASecondValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 3,
            .option_name = "enabled"
        };
        const auto actual = parse(scalar_commands, {"list", "--enabled", "false", "--enabled"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, ReportsDuplicateBeforeConvertingTheRepeatedValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 3,
            .option_name = "limit"
        };
        const auto actual = parse(scalar_commands, {"list", "--limit", "10", "--limit", "bad"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, RejectsEqualsSeparatedValues)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionSyntax,
            .argument_index = 3
        };
        const auto actual = parse(scalar_commands, {"policies", "show", "20", "--format=json"});

        EXPECT_EQ(expected, actual);
    }

    TEST(ScalarOptionParsingTest, DoesNotResumePositionalParsingAfterAnOptionValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 3
        };
        const auto actual = parse(scalar_commands, {"list", "--limit", "10", "active"});

        EXPECT_EQ(expected, actual);
    }

    /// Each input supplies a value token, even when the token is an empty string.
    class InvalidLimitTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidLimitTest, ReportsInvalidUnsignedValueAtItsInputIndex)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 2,
            .option_name = "limit",
            .expected_type = ValueType::UnsignedInteger
        };
        const auto actual = parse(scalar_commands, {"list", "--limit", GetParam()});

        EXPECT_EQ(expected, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        ScalarOptions,
        InvalidLimitTest,
        ::testing::Values("", "-1", "10x", "1,2", "18446744073709551616")
    );

    /// Test-only command covering the five supported collection element types.
    const std::vector<CommandDefinition> collection_commands{
        {
            .name = "findings",
            .summary = "Manage findings.",
            .subcommands = {
                {
                    .name = "list",
                    .summary = "List findings.",
                    .arguments = {{.name = "scope", .required = false}},
                    .options = {
                        {.name = "verbose"},
                        {
                            .name = "output-file",
                            .kind = OptionKind::Scalar,
                            .value = ValueDefinition{}
                        },
                        {
                            .name = "severity",
                            .kind = OptionKind::Collection,
                            .value = ValueDefinition{
                                .type = ValueType::Enumeration,
                                .allowed_values = {"low", "moderate", "severe", "very high"}
                            }
                        },
                        {
                            .name = "ids",
                            .kind = OptionKind::Collection,
                            .value = ValueDefinition{.type = ValueType::UnsignedInteger}
                        },
                        {
                            .name = "offsets",
                            .kind = OptionKind::Collection,
                            .value = ValueDefinition{.type = ValueType::Integer}
                        },
                        {
                            .name = "thresholds",
                            .kind = OptionKind::Collection,
                            .value = ValueDefinition{.type = ValueType::Float}
                        },
                        {
                            .name = "enabled",
                            .kind = OptionKind::Collection,
                            .value = ValueDefinition{.type = ValueType::Boolean}
                        }
                    }
                }
            }
        }
    };

    TEST(CollectionOptionParsingTest, LeavesOmittedCollectionsAbsent)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .flags = {"verbose"}
        };
        const auto actual = parse(collection_commands, {"findings", "list", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, StoresASingleElementAsACollection)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .collection_options = {{"severity", {std::string{"moderate"}}}}
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--severity", "moderate"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, TrimsAsciiWhitespaceAndPreservesOrderAndInternalSpaces)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .collection_options = {
                {"severity", {std::string{"severe"}, std::string{"very high"}, std::string{"low"}}}
            }
        };
        // All six ASCII whitespace characters occur at element boundaries.
        const auto actual = parse(collection_commands, {
            "findings", "list", "--severity", "\tsevere ,\nvery high\r,\f low\v"
        });

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, CombinesCollectionsWithPositionalsFlagsAndScalars)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .positional_arguments = {{"scope", std::string{"active"}}},
            .flags = {"verbose"},
            .scalar_options = {{"output-file", std::string{"Reports, 2026.csv"}}},
            .collection_options = {
                {"ids", {std::uint64_t{42}, std::uint64_t{7}}},
                {"severity", {std::string{"moderate"}, std::string{"severe"}}}
            }
        };
        const auto actual = parse(collection_commands, {
            "findings", "list", "active", "--ids", "0042, 7", "--verbose",
            "--output-file", "Reports, 2026.csv", "--severity", "moderate,severe"
        });

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ConvertsSignedIntegersAndFloatsIndependently)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .collection_options = {
                {"offsets", {std::int64_t{-10}, std::int64_t{0}, std::int64_t{2}}},
                {"thresholds", {-0.5, 2.0, 1000.0}}
            }
        };
        const auto actual = parse(collection_commands, {
            "findings", "list", "--offsets", "-10, 0,2", "--thresholds", "-0.5,2,1e3"
        });

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, PreservesBooleanFalseAndTrueInInputOrder)
    {
        const ParseResult expected = ParsedCommand{
            .command_path = {"findings", "list"},
            .collection_options = {{"enabled", {false, true}}}
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--enabled", "false, true"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsMissingValueAtEndOfInput)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingOptionValue,
            .argument_index = 2,
            .option_name = "severity"
        };
        const auto actual = parse(collection_commands, {"findings", "list", "--severity"});

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsMissingValueBeforeAnotherOption)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::MissingOptionValue,
            .argument_index = 2,
            .option_name = "ids"
        };
        const auto actual = parse(collection_commands, {"findings", "list", "--ids", "--verbose"});

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, RejectsRepeatedOptionsEvenWithDistinctElements)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 4,
            .option_name = "severity"
        };
        const auto actual = parse(collection_commands, {
            "findings", "list", "--severity", "moderate", "--severity", "severe"
        });

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsRepeatedOptionBeforeCheckingForItsValue)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateOption,
            .argument_index = 5,
            .option_name = "ids"
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--ids", "1,2", "--verbose", "--ids"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ConsumesOnlyOneValueToken)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::UnexpectedArgument,
            .argument_index = 4
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--severity", "low,moderate", "severe"}
        );

        EXPECT_EQ(expected, actual);
    }

    /// A supplied value token and the zero-based position of its first empty element.
    using EmptyElementCase = std::pair<std::string, std::size_t>;

    class EmptyCollectionElementTest : public ::testing::TestWithParam<EmptyElementCase>
    {
    };

    TEST_P(EmptyCollectionElementTest, ReportsEmptyElementAfterTrimming)
    {
        const auto& [input, index] = GetParam();
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::EmptyCollectionElement,
            .argument_index = 3,
            .option_name = "severity",
            .element_index = index
        };
        const auto actual = parse(collection_commands, {"findings", "list", "--severity", input});

        EXPECT_EQ(expected, actual);
    }

    INSTANTIATE_TEST_SUITE_P(
        CollectionOptions,
        EmptyCollectionElementTest,
        ::testing::Values(
            EmptyElementCase{"", 0},
            EmptyElementCase{" \t ", 0},
            EmptyElementCase{",low", 0},
            EmptyElementCase{"low,,severe", 1},
            EmptyElementCase{"moderate, ,severe", 1},
            EmptyElementCase{"low,moderate,", 2}
        )
    );

    TEST(CollectionOptionParsingTest, ReportsCaseMismatchedChoiceBeforeALaterEmptyElement)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 4,
            .option_name = "severity",
            .expected_type = ValueType::Enumeration,
            .element_index = 1
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--verbose", "--severity", "low,Severe,"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsInvalidUnsignedElementAfterAnotherCollection)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 5,
            .option_name = "ids",
            .expected_type = ValueType::UnsignedInteger,
            .element_index = 2
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--severity", "low", "--ids", "7,42,-1"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, RejectsPartiallyConvertedIntegerElements)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 3,
            .option_name = "offsets",
            .expected_type = ValueType::Integer,
            .element_index = 0
        };
        const auto actual = parse(collection_commands, {"findings", "list", "--offsets", "2x,3"});

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, RejectsNonFiniteFloatElements)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 3,
            .option_name = "thresholds",
            .expected_type = ValueType::Float,
            .element_index = 1
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--thresholds", "0.5,NaN"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, RejectsInvalidBooleanElements)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::InvalidOptionValue,
            .argument_index = 3,
            .option_name = "enabled",
            .expected_type = ValueType::Boolean,
            .element_index = 1
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--enabled", "true,False"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsNonAdjacentDuplicatesAfterTrimming)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateCollectionElement,
            .argument_index = 3,
            .option_name = "severity",
            .element_index = 2
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--severity", "moderate,severe, moderate "}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, ReportsEquivalentIntegersBeforeALaterInvalidElement)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateCollectionElement,
            .argument_index = 3,
            .option_name = "ids",
            .element_index = 1
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--ids", "42,0042,bad"}
        );

        EXPECT_EQ(expected, actual);
    }

    TEST(CollectionOptionParsingTest, RejectsEquivalentFloatSpellingsAfterConversion)
    {
        const ParseResult expected = ParseError{
            .code = ParseErrorCode::DuplicateCollectionElement,
            .argument_index = 3,
            .option_name = "thresholds",
            .element_index = 1
        };
        const auto actual = parse(
            collection_commands, {"findings", "list", "--thresholds", "1.0,1e0"}
        );

        EXPECT_EQ(expected, actual);
    }
}
