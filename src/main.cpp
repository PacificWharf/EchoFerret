/**
 * @file
 * @brief Command-line entry point for Echo Ferret.
 */
#include "version.hpp"

#include <iostream>
#include <string_view>

/**
 * @brief Prints the application version for the version command.
 *
 * @param argc Number of arguments, including the program name.
 * @param argv Command-line arguments.
 * @return Zero on success or two for invalid usage.
 */
int main(int argc, char* argv[])
{
    if (argc != 2 || std::string_view{argv[1]} != "version")
    {
        std::cerr << "Usage: echoferret version\n";
        return 2;
    }

    std::cout << echoferret::version << '\n';
    return 0;
}
