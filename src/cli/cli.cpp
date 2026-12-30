/**
 * @file
 * @brief Provides the CLI function shared by the executable and its tests.
 */
#include "cli.hpp"
#include "version.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace echoferret::cli
{
    CliResult run_cli(const std::vector<std::string_view>& arguments)
    {
        if (arguments.size() != 1 || arguments[0] != "version")
        {
            return CliResult{
                .exit_code = 2,
                .stdout_text = "",
                .stderr_text = "Usage: echoferret version\n"
            };
        }

        return CliResult{
            .exit_code = 0,
            .stdout_text = std::string{echoferret::version} + "\n",
            .stderr_text = ""
        };
    }
}
