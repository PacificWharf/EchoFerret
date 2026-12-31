#include "command_validation.hpp"

#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
    using cli_parser::CommandDefinition;
    using cli_parser::DefinitionErrorCode;
    using cli_parser::DefinitionValidationResult;
    using cli_parser::validate_commands;

    /// Supplies one valid command name per test case.
    class ValidCommandNameTest : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(ValidCommandNameTest, AcceptsName)
    {
        const auto& name = GetParam();
        const auto errors = validate_commands({{.name = name, .summary = ""}});

        EXPECT_TRUE(errors.empty());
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

    /// Supplies one invalid command name per test case.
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
                .definition_path = {0}
            }
        };
        const auto actual = validate_commands({{.name = name, .summary = ""}});

        EXPECT_EQ(expected, actual);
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
                .definition_path = {0, 2}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies", "show"},
                .definition_path = {0, 3}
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
                .definition_path = {1}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Version"},
                .definition_path = {2}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"Version"},
                .definition_path = {2}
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
                .definition_path = {0, 0}
            },
            {
                .code = DefinitionErrorCode::DuplicateCommandName,
                .command_path = {"policies"},
                .definition_path = {1}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"policies", "Show"},
                .definition_path = {1, 0}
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
                .definition_path = {0}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Policies", "exclusions", "Add"},
                .definition_path = {0, 1, 0}
            },
            {
                .code = DefinitionErrorCode::InvalidCommandName,
                .command_path = {"Findings"},
                .definition_path = {1}
            }
        };

        EXPECT_EQ(expected, validate_commands(commands));
    }
}
