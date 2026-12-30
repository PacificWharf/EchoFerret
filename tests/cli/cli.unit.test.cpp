#include "cli.hpp"

#include <gtest/gtest.h>
#include <string>

namespace
{
    TEST(CliTest, PrintsProjectVersion)
    {
        const auto result = echoferret::cli::run_cli({"version"});

        EXPECT_EQ(0, result.exit_code);
        EXPECT_EQ(std::string{EXPECTED_VERSION} + "\n", result.stdout_text);
        EXPECT_EQ("", result.stderr_text);
    }

    TEST(CliTest, RejectsMissingCommand)
    {
        const auto result = echoferret::cli::run_cli({});

        EXPECT_EQ(2, result.exit_code);
        EXPECT_EQ("", result.stdout_text);
        EXPECT_EQ("Usage: echoferret version\n", result.stderr_text);
    }

    TEST(CliTest, RejectsUnknownCommand)
    {
        const auto result = echoferret::cli::run_cli({"unknown"});

        EXPECT_EQ(2, result.exit_code);
        EXPECT_EQ("", result.stdout_text);
        EXPECT_EQ("Usage: echoferret version\n", result.stderr_text);
    }

    TEST(CliTest, RejectsExtraArguments)
    {
        const auto result = echoferret::cli::run_cli({"version", "extra"});

        EXPECT_EQ(2, result.exit_code);
        EXPECT_EQ("", result.stdout_text);
        EXPECT_EQ("Usage: echoferret version\n", result.stderr_text);
    }
}
