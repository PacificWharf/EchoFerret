#include "command_validation.hpp"

#include <gtest/gtest.h>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace
{
    using cli_parser::CommandDefinition;
    using cli_parser::DefinitionError;
    using cli_parser::DefinitionErrorCode;
    using cli_parser::DefinitionValidationResult;
    using cli_parser::OptionKind;
    using cli_parser::validate_commands;
    using cli_parser::ValueDefinition;
    using cli_parser::ValueType;

    /// Supplies one valid name for command, argument and option tests.
    class ValidCommandNameTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(ValidCommandNameTest, AcceptsName)
    {
        const auto& name = GetParam();
        const auto errors = validate_commands({{.name = name, .summary = ""}});

        EXPECT_TRUE(errors.empty());
    }

    TEST_P(ValidCommandNameTest, AcceptsArgumentName)
    {
        const auto& name = GetParam();
        const CommandDefinition command{
            .name = "show",
            .summary = "",
            .arguments = {{.name = name}}
        };

        EXPECT_TRUE(validate_commands({command}).empty());
    }

    TEST_P(ValidCommandNameTest, AcceptsOptionName)
    {
        const CommandDefinition command{
            .name = "show",
            .summary = "",
            .options = {{.name = GetParam()}}
        };

        EXPECT_TRUE(validate_commands({command}).empty());
    }

    INSTANTIATE_TEST_SUITE_P(
        CommandNames,
        ValidCommandNameTest,
        ::testing::Values(
            "a",
            "version",
            "ipv6",
            "file-integrity",
            "a-0",
            "sha256-sum-2"
        )
    );

    /// Supplies one invalid name for command, argument and option tests.
    class InvalidCommandNameTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidCommandNameTest, ReportsInvalidName)
    {
        const auto& name = GetParam();
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {name},
                .command_index_path = {0}
            }
        };
        const auto actual = validate_commands({{.name = name, .summary = ""}});

        EXPECT_EQ(expected, actual);
    }

    TEST_P(InvalidCommandNameTest, ReportsInvalidArgumentName)
    {
        const auto& name = GetParam();
        const CommandDefinition command{
            .name = "show",
            .summary = "",
            .arguments = {{.name = name}}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 0
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST_P(InvalidCommandNameTest, ReportsInvalidOptionName)
    {
        const CommandDefinition command{
            .name = "show",
            .summary = "",
            .options = {{.name = GetParam()}}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidOptionName,
                .command_path = {"show"},
                .command_index_path = {0},
                .option_index = 0
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    INSTANTIATE_TEST_SUITE_P(
        CommandNames,
        InvalidCommandNameTest,
        ::testing::Values(
            "",
            "Version",
            "fileIntegrity",
            "2fa",
            "123",
            "-version",
            "version-",
            "file--integrity",
            "file_integrity",
            "file integrity",
            " version",
            "version ",
            "file.name",
            "café"
        )
    );

    TEST(CommandValidationTest, AcceptsEmptyRegistry)
    {
        EXPECT_TRUE(validate_commands({}).empty());
    }

    TEST(CommandValidationTest, AllowsEmptySummariesAndSameNameUnderDifferentParents)
    {
        const std::vector<CommandDefinition> commands{
            {
                .name = "policies",
                .summary = "",
                .subcommands = {{.name = "show", .summary = ""}}
            },
            {
                .name = "findings",
                .summary = "",
                .subcommands = {{.name = "show", .summary = ""}}
            }
        };

        EXPECT_TRUE(validate_commands(commands).empty());
    }

    TEST(CommandValidationTest, ReportsEachRepeatedSiblingOnceAfterTheFirst)
    {
        const std::vector<CommandDefinition> commands{
            {
                .name = "policies",
                .summary = "Manage policies.",
                .subcommands = {
                    {.name = "show", .summary = "Show a policy."},
                    {.name = "validate", .summary = "Validate a policy."},
                    {.name = "show", .summary = "Second definition."},
                    {.name = "show", .summary = "Third definition."}
                }
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies", "show"},
                .command_index_path = {0, 2}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies", "show"},
                .command_index_path = {0, 3}
            }
        };

        EXPECT_EQ(expected, validate_commands(commands));
    }

    TEST(CommandValidationTest, ChecksExactSpellingAndReportsInvalidNamesBeforeDuplicates)
    {
        const std::vector<CommandDefinition> commands{
            {.name = "version", .summary = ""},
            {.name = "Version", .summary = ""},
            {.name = "Version", .summary = ""}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Version"},
                .command_index_path = {1}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Version"},
                .command_index_path = {2}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"Version"},
                .command_index_path = {2}
            }
        };

        EXPECT_EQ(expected, validate_commands(commands));
    }

    TEST(CommandValidationTest, DistinguishesChildrenOfDuplicateParents)
    {
        const CommandDefinition policies{
            .name = "policies",
            .summary = "",
            .subcommands = {{.name = "Show", .summary = ""}}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"policies", "Show"},
                .command_index_path = {0, 0}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies"},
                .command_index_path = {1}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"policies", "Show"},
                .command_index_path = {1, 0}
            }
        };

        EXPECT_EQ(expected, validate_commands({policies, policies}));
    }

    TEST(CommandValidationTest, VisitsInvalidParentsAndDescendantsInDepthFirstOrder)
    {
        const std::vector<CommandDefinition> commands{
            {
                .name = "Policies",
                .summary = "",
                .subcommands = {
                    {.name = "show", .summary = ""},
                    {
                        .name = "exclusions",
                        .summary = "",
                        .subcommands = {{.name = "Add", .summary = ""}}
                    }
                }
            },
            {.name = "Findings", .summary = ""}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Policies"},
                .command_index_path = {0}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Policies", "exclusions", "Add"},
                .command_index_path = {0, 1, 0}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Findings"},
                .command_index_path = {1}
            }
        };

        EXPECT_EQ(expected, validate_commands(commands));
    }

    TEST(CommandValidationTest, AllowsTrailingOptionalArgumentsAndReusedNamesAcrossCommands)
    {
        const std::vector<CommandDefinition> commands{
            {
                .name = "show",
                .summary = "",
                .arguments = {
                    {.name = "id", .value = {.type = ValueType::UnsignedInteger}},
                    {.name = "field", .required = false},
                    {.name = "format", .required = false}
                }
            },
            {
                .name = "list",
                .summary = "",
                .arguments = {
                    {.name = "field", .required = false},
                    {.name = "format", .required = false}
                }
            }
        };

        EXPECT_TRUE(validate_commands(commands).empty());
    }

    TEST(CommandValidationTest, ReportsEachRepeatedArgumentNameAfterTheFirst)
    {
        const CommandDefinition command{
            .name = "compare",
            .summary = "",
            .arguments = {{.name = "id"}, {.name = "field"}, {.name = "id"}, {.name = "id"}}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::DuplicateArgumentName,
                .command_path = {"compare"},
                .command_index_path = {0},
                .argument_index = 2
            },
            {
                .code = DefinitionErrorCode::DuplicateArgumentName,
                .command_path = {"compare"},
                .command_index_path = {0},
                .argument_index = 3
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(CommandValidationTest, ReportsEveryRequiredArgumentAfterAnOptionalOne)
    {
        const CommandDefinition command{
            .name = "compare",
            .summary = "",
            .arguments = {
                {.name = "field", .required = false},
                {.name = "source"},
                {.name = "target"}
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::RequiredArgumentAfterOptional,
                .command_path = {"compare"},
                .command_index_path = {0},
                .argument_index = 1
            },
            {
                .code = DefinitionErrorCode::RequiredArgumentAfterOptional,
                .command_path = {"compare"},
                .command_index_path = {0},
                .argument_index = 2
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(CommandValidationTest, AllowsDistinctNonemptyValuesWithinEachEnumeration)
    {
        const CommandDefinition command{
            .name = "convert",
            .summary = "",
            .arguments = {
                {
                    .name = "from",
                    .value = {
                        .type = ValueType::Enumeration,
                        .allowed_values = {"JSON", "json", " json ", " ", "read/write"}
                    }
                },
                {
                    .name = "to",
                    .value = {.type = ValueType::Enumeration, .allowed_values = {"json"}}
                }
            }
        };

        EXPECT_TRUE(validate_commands({command}).empty());
    }

    TEST(CommandValidationTest, ChecksAllowedValuesOnlyForEnumerations)
    {
        const CommandDefinition command{
            .name = "export",
            .summary = "",
            .arguments = {
                {.name = "format", .value = {.type = ValueType::Enumeration}},
                {.name = "path", .value = {.allowed_values = {"", ""}}}
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::MissingAllowedValues,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 0
            },
            {
                .code = DefinitionErrorCode::UnexpectedAllowedValues,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(CommandValidationTest, ReportsEmptyAndRepeatedValuesInDeclarationOrder)
    {
        const CommandDefinition command{
            .name = "export",
            .summary = "",
            .arguments = {
                {.name = "path"},
                {
                    .name = "format",
                    .value = {
                        .type = ValueType::Enumeration,
                        .allowed_values = {"", "json", "json", "", "json"}
                    }
                }
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::EmptyAllowedValue,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1,
                .allowed_value_index = 0
            },
            {
                .code = DefinitionErrorCode::DuplicateAllowedValue,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1,
                .allowed_value_index = 2
            },
            {
                .code = DefinitionErrorCode::EmptyAllowedValue,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1,
                .allowed_value_index = 3
            },
            {
                .code = DefinitionErrorCode::DuplicateAllowedValue,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1,
                .allowed_value_index = 3
            },
            {
                .code = DefinitionErrorCode::DuplicateAllowedValue,
                .command_path = {"export"},
                .command_index_path = {0},
                .argument_index = 1,
                .allowed_value_index = 4
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(CommandValidationTest, ReportsAllErrorsOnEachArgumentInRuleOrder)
    {
        const CommandDefinition command{
            .name = "show",
            .summary = "",
            .arguments = {
                {.name = "id"},
                {.name = "Id", .required = false},
                {.name = "Id", .value = {.type = ValueType::Enumeration}}
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 1
            },
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 2
            },
            {
                .code = DefinitionErrorCode::DuplicateArgumentName,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 2
            },
            {
                .code = DefinitionErrorCode::RequiredArgumentAfterOptional,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 2
            },
            {
                .code = DefinitionErrorCode::MissingAllowedValues,
                .command_path = {"show"},
                .command_index_path = {0},
                .argument_index = 2
            }
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(CommandValidationTest, ReportsGroupOnceThenChecksItsArgumentsBeforeChildren)
    {
        const std::vector<CommandDefinition> commands{
            {.name = "policies", .summary = ""},
            {
                .name = "policies",
                .summary = "",
                .arguments = {{.name = "id"}, {.name = "Field"}},
                .subcommands = {
                    {.name = "list", .summary = ""},
                    {.name = "show", .summary = "", .arguments = {{.name = "Id"}}}
                }
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies"},
                .command_index_path = {1}
            },
            {
                .code = DefinitionErrorCode::ArgumentsOnCommandGroup,
                .command_path = {"policies"},
                .command_index_path = {1}
            },
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"policies"},
                .command_index_path = {1},
                .argument_index = 1
            },
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"policies", "show"},
                .command_index_path = {1, 1},
                .argument_index = 0
            }
        };

        EXPECT_EQ(expected, validate_commands(commands));
    }

    /**
     * @brief Builds an expected error for tests with a single root command named "list".
     * @param[in] code The expected validation error.
     * @param[in] option_index Zero-based position in the command's options.
     * @param[in] allowed_value_index Position of a specific enumeration choice, if applicable.
     * @return The complete error, including both command paths.
     */
    DefinitionError list_option_error(
        DefinitionErrorCode code,
        std::size_t option_index,
        std::optional<std::size_t> allowed_value_index = std::nullopt
    )
    {
        return DefinitionError{
            .code = code,
            .command_path = {"list"},
            .command_index_path = {0},
            .option_index = option_index,
            .allowed_value_index = allowed_value_index
        };
    }

    TEST(OptionValidationTest, AllowsEmptySummariesAndReusedNamesAcrossCommands)
    {
        const std::vector<CommandDefinition> commands{
            {
                .name = "list",
                .summary = "",
                .options = {
                    {.name = "verbose"},
                    {.name = "output", .kind = OptionKind::Scalar, .value = ValueDefinition{}}
                }
            },
            {.name = "show", .summary = "", .options = {{.name = "verbose"}}}
        };

        EXPECT_TRUE(validate_commands(commands).empty());
    }

    TEST(OptionValidationTest, ReportsEachRepeatedNameAcrossOptionKinds)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {
                {.name = "filter"},
                {.name = "filter", .kind = OptionKind::Scalar, .value = ValueDefinition{}},
                {
                    .name = "filter",
                    .kind = OptionKind::Collection,
                    .value = ValueDefinition{.type = ValueType::Integer}
                }
            }
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::DuplicateOptionName, 1),
            list_option_error(DefinitionErrorCode::DuplicateOptionName, 2)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, ChecksExactSpellingAndReportsInvalidNamesBeforeDuplicates)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {{.name = "verbose"}, {.name = "Verbose"}, {.name = "Verbose"}}
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::InvalidOptionName, 1),
            list_option_error(DefinitionErrorCode::InvalidOptionName, 2),
            list_option_error(DefinitionErrorCode::DuplicateOptionName, 2)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, ReportsArgumentNameConflictsOnEachMatchingOptionInRuleOrder)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .arguments = {{.name = "format"}},
            .options = {
                {.name = "verbose"},
                {.name = "format"},
                {.name = "format", .kind = OptionKind::Scalar}
            }
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::OptionNameConflictsWithArgument, 1),
            list_option_error(DefinitionErrorCode::DuplicateOptionName, 2),
            list_option_error(DefinitionErrorCode::OptionNameConflictsWithArgument, 2),
            list_option_error(DefinitionErrorCode::MissingOptionValueDefinition, 2)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, RequiresValueDefinitionsOnlyForScalarsAndCollections)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {
                {.name = "verbose", .value = ValueDefinition{}},
                {.name = "format", .kind = OptionKind::Scalar},
                {.name = "severity", .kind = OptionKind::Collection}
            }
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::UnexpectedOptionValueDefinition, 0),
            list_option_error(DefinitionErrorCode::MissingOptionValueDefinition, 1),
            list_option_error(DefinitionErrorCode::MissingOptionValueDefinition, 2)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, ChecksAllowedValuesEvenOnFlagsAndUnsupportedCollections)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {
                {.name = "verbose", .value = ValueDefinition{.type = ValueType::Enumeration}},
                {
                    .name = "paths",
                    .kind = OptionKind::Collection,
                    .value = ValueDefinition{.type = ValueType::String, .allowed_values = {"logs"}}
                }
            }
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::UnexpectedOptionValueDefinition, 0),
            list_option_error(DefinitionErrorCode::MissingAllowedValues, 0),
            list_option_error(DefinitionErrorCode::UnsupportedCollectionType, 1),
            list_option_error(DefinitionErrorCode::UnexpectedAllowedValues, 1)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, PreservesCommasAndWhitespaceInScalarEnumerationChoices)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {{
                .name = "format",
                .kind = OptionKind::Scalar,
                .value = ValueDefinition{
                    .type = ValueType::Enumeration,
                    .allowed_values = {"a,b", "json", " json ", "JSON", " "}
                }
            }}
        };

        EXPECT_TRUE(validate_commands({command}).empty());
    }

    TEST(OptionValidationTest, ReportsEmptyAndRepeatedScalarChoicesAtTheirOriginalIndices)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {{
                .name = "format",
                .kind = OptionKind::Scalar,
                .value = ValueDefinition{
                    .type = ValueType::Enumeration,
                    .allowed_values = {"json", "", "json", ""}
                }
            }}
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::EmptyAllowedValue, 0, 1),
            list_option_error(DefinitionErrorCode::DuplicateAllowedValue, 0, 2),
            list_option_error(DefinitionErrorCode::EmptyAllowedValue, 0, 3),
            list_option_error(DefinitionErrorCode::DuplicateAllowedValue, 0, 3)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, AcceptsNumericAndBooleanCollectionTypes)
    {
        for (const auto type : {ValueType::Integer, ValueType::UnsignedInteger,
                                ValueType::Float, ValueType::Boolean})
        {
            const CommandDefinition command{
                .name = "list",
                .summary = "",
                .options = {{
                    .name = "values",
                    .kind = OptionKind::Collection,
                    .value = ValueDefinition{.type = type}
                }}
            };

            EXPECT_TRUE(validate_commands({command}).empty())
                << "Element type: " << ::testing::PrintToString(type);
        }
    }

    TEST(OptionValidationTest, RejectsCollectionsOfUnrestrictedStrings)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {{
                .name = "paths",
                .kind = OptionKind::Collection,
                .value = ValueDefinition{}
            }}
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::UnsupportedCollectionType, 0)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, AllowsInternalSpacesInCollectionEnumerationChoices)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {{
                .name = "severity",
                .kind = OptionKind::Collection,
                .value = ValueDefinition{
                    .type = ValueType::Enumeration,
                    .allowed_values = {"high", "very high", "High"}
                }
            }}
        };

        EXPECT_TRUE(validate_commands({command}).empty());
    }

    TEST(OptionValidationTest, ReportsCollectionChoiceErrorsInDeclarationAndRuleOrder)
    {
        const CommandDefinition command{
            .name = "list",
            .summary = "",
            .options = {
                {.name = "verbose"},
                {
                    .name = "severity",
                    .kind = OptionKind::Collection,
                    .value = ValueDefinition{
                        .type = ValueType::Enumeration,
                        .allowed_values = {"high", "a,b", " high", "high\t", "", "a,b", " a,b "}
                    }
                }
            }
        };
        const DefinitionValidationResult expected{
            list_option_error(DefinitionErrorCode::InvalidCollectionAllowedValue, 1, 1),
            list_option_error(DefinitionErrorCode::InvalidCollectionAllowedValue, 1, 2),
            list_option_error(DefinitionErrorCode::InvalidCollectionAllowedValue, 1, 3),
            list_option_error(DefinitionErrorCode::EmptyAllowedValue, 1, 4),
            list_option_error(DefinitionErrorCode::DuplicateAllowedValue, 1, 5),
            list_option_error(DefinitionErrorCode::InvalidCollectionAllowedValue, 1, 5),
            // Both splitting and trimming would change this choice. Report it once.
            list_option_error(DefinitionErrorCode::InvalidCollectionAllowedValue, 1, 6)
        };

        EXPECT_EQ(expected, validate_commands({command}));
    }

    TEST(OptionValidationTest, ReportsOptionsOnGroupOnceEvenWithoutPositionalArguments)
    {
        const CommandDefinition group{
            .name = "policies",
            .summary = "",
            .options = {{.name = "verbose"}, {.name = "quiet"}},
            .subcommands = {{.name = "list", .summary = ""}}
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::OptionsOnCommandGroup,
                .command_path = {"policies"},
                .command_index_path = {0}
            }
        };

        EXPECT_EQ(expected, validate_commands({group}));
    }

    TEST(OptionValidationTest, ChecksGroupPlacementThenArgumentsThenOptionsBeforeChildren)
    {
        const CommandDefinition group{
            .name = "policies",
            .summary = "",
            .arguments = {{.name = "Id"}},
            .options = {{.name = "--verbose"}},
            .subcommands = {
                {.name = "show", .summary = ""},
                {
                    .name = "list",
                    .summary = "",
                    .options = {{.name = "verbose"}, {.name = "format", .kind = OptionKind::Scalar}}
                }
            }
        };
        const DefinitionValidationResult expected{
            {
                .code = DefinitionErrorCode::ArgumentsOnCommandGroup,
                .command_path = {"policies"},
                .command_index_path = {0}
            },
            {
                .code = DefinitionErrorCode::OptionsOnCommandGroup,
                .command_path = {"policies"},
                .command_index_path = {0}
            },
            {
                .code = DefinitionErrorCode::InvalidArgumentName,
                .command_path = {"policies"},
                .command_index_path = {0},
                .argument_index = 0
            },
            {
                .code = DefinitionErrorCode::InvalidOptionName,
                .command_path = {"policies"},
                .command_index_path = {0},
                .option_index = 0
            },
            {
                .code = DefinitionErrorCode::MissingOptionValueDefinition,
                .command_path = {"policies", "list"},
                .command_index_path = {0, 1},
                .option_index = 1
            }
        };

        EXPECT_EQ(expected, validate_commands({group}));
    }
}
