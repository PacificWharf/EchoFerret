# Developing Echo Ferret

The [README](README.md) guides the project's design and scope. This guide records the
development decisions made so far and the checks contributors should expect. The project
currently builds a CLI with one command, `echoferret version`. Monitoring remains planned.

## Agreed development tools

| Area | Decision | Rationale |
| --- | --- | --- |
| Platform | Native Linux on Debian and Ubuntu | Develop and verify the same application on both distributions. |
| Language | C++20 | Use a common language baseline across both distributions without requiring C++23 features. |
| Build | CMake | Describe the application and test builds together and keep generated files outside the source tree. |
| Development scripts | POSIX-compatible `/bin/sh` | Allow developers to check prerequisites even before installing GNU Make. |
| Development commands | GNU Make | Provide short, discoverable commands from the repository root. |
| Dependencies | APT and CMake | Install distribution packages with APT and locate the required libraries during CMake configuration. |
| Application tests | C++20 and GoogleTest | Write unit, integration and end-to-end tests in the same language as the application. |
| Test discovery and execution | CTest | Use CMake's GoogleTest integration to discover and run individual tests. |
| Formatting | Clang-Format | Apply a consistent style to C++ source files and headers. |
| Static analysis | Clang-Tidy | Detect likely defects and enforce agreed coding conventions. |
| Source documentation | Doxygen | Check documentation during development and generate a browsable reference. |

The initial architecture target is x86-64. The build file requests CMake 3.13 or
newer. Minimum supported distribution and tool versions remain open pending verification.

Formatting and lint checks should leave the working tree unchanged. Run automatic
fixes separately so their effects can be reviewed.

## Daemon runtime requirements

Design the installed daemon to run without a shell, Make, CMake or a compiler.
Configure systemd to start the compiled executable directly. Use native Linux and
POSIX interfaces or established libraries wherever available. For example, read file
metadata through a system call instead of invoking a shell to parse command output.
This keeps runtime dependencies small and avoids interpreting collected data as
shell syntax. Development and package maintenance scripts may use a shell.

## Project metadata and versioning

Define the project name, description and application version in the root
`CMakeLists.txt` using CMake's `project()` command. The [license](LICENSE) records
the project's MIT terms.

Start at **`0.1.0`** and follow [Semantic Versioning](https://semver.org/).
During initial development, `0.y.z` interfaces may change. From `1.0.0` onward,
increment the major version for incompatible changes, the minor version for compatible
additions and the patch version for compatible fixes. Consider policy syntax, configuration,
CLI behavior and persistent data formats when assessing compatibility.

Maintain the application version in one place. Use CMake's `PROJECT_VERSION` to generate
a header in the build directory for the CLI and daemon. Use the same value for Doxygen
and the application version in future Debian packages. Track Debian packaging revisions
separately. For example, `0.1.0-1` and `0.1.0-2` can both package Echo Ferret `0.1.0`.

## Development commands

Run **`make`** or **`make help`** in the project root to list available commands.
`make build` runs `check-build-deps` before configuring and building the CLI with
CMake. A failed check stops the build before configuration.

We verified a clean build and an incremental build on Ubuntu 24.04.4 LTS (x86-64)
with GNU Make 4.3, CMake 3.28.3 and G++ 13.3.0. Running `make build` again with
unchanged sources skipped compilation and linking.

Run `./build/echoferret version` to print the version number and exit successfully.
The current CLI prints usage to standard error and exits with status 2 for missing,
unknown or extra arguments. The [planned CLI](#cli-design) changes the behavior
when invoked without arguments.

The available targets are `help`, `doctor`, `check-build-deps` and `build`. The remaining
commands below, including the [GoogleTest and CTest workflow](#testing), are planned.

| Command | Purpose |
| --- | --- |
| `make help` | List available commands and their purposes. |
| `make doctor` | Check build packages and commands without changing the system. |
| `make check-build-deps` | Run the same checks quietly before building. |
| `make configure` | Configure the development build with CMake. |
| `make build` | Configure as needed and compile the application. |
| `make debug` | Build with debugging information. |
| `make release` | Build optimized executables locally. |
| `make run` | Run the development build locally. |
| `make test` | Build the required targets and run all default unit, integration and end-to-end tests through CTest. |
| `make test-unit` | Run the unit tests. |
| `make test-integration` | Run the integration tests. |
| `make test-e2e` | Run the end-to-end tests against the compiled executables. |
| `make coverage` | Measure combined unit and integration coverage against the [coverage policy](#coverage-policy). |
| `make sanitize` | Run tests with sanitizers enabled. |
| `make format` | Apply Clang-Format to project sources and headers. |
| `make format-check` | Check formatting without rewriting files. |
| `make lint` | Run Clang-Tidy without applying fixes. |
| `make lint-fix` | Apply available Clang-Tidy fixes for review. |
| `make docs-check` | Validate source documentation and fail on Doxygen warnings. |
| `make docs` | Generate the HTML reference in the build directory. |
| `make check` | Check formatting, lint, documentation, compilation, tests and coverage. |
| `make clean` | Remove project-generated build output. |
| `make package` | Build a local Debian package once packaging is available. |

Commands should handle their prerequisites. For example, `make test` should configure
and build what it needs before running the tests. Keep installation, deployment and
publication separate from building, checking and packaging.

## CLI design

The following decisions guide the next CLI changes. Only `echoferret version` is
implemented today. Keep `version` as the command for printing the version number
and defer a `--version` alias.

### Commands and help

Organize related operations under nested subcommands. Use one explicit help
interface, `echoferret help [<command> [<subcommand>...]]`. The words after
`help` follow the same path through the command hierarchy as the command itself.
This keeps help handling in one place and leaves positional arguments unambiguous.
Do not add `-h`, `--help` or a trailing `help` alias.

- Running `echoferret` or `echoferret help` displays the same general help.
- Running `echoferret help version` describes how to use the version command.
- A command that only groups subcommands displays its own help when invoked
  alone. For example, if we add a `policy` group, `echoferret policy` and
  `echoferret help policy` would both list its subcommands. A request such as
  `echoferret help policy validate` would describe the nested operation.

Successful help requests write to standard output and return 0. Help must work
without a running daemon and must never execute the command being described.
An unknown command or subcommand at any level, including in a help request,
produces a diagnostic on standard error and returns 2.

### Command metadata

Use a shared command registry for command lookup and help. Each entry describes
the command's name, summary, detailed description, usage, arguments, options,
examples and subcommands as applicable. Use summaries for command listings and
the full entry for detailed help. Registering a command makes it discoverable
without adding help logic to its handler or maintaining a separate command list.

### Output

Send requested results to standard output and diagnostics to standard error.
Keep terminal formatting consistent across commands. Detect color support,
respect `NO_COLOR` and keep redirected output plain. Always convey status in text
so the output remains meaningful without color.

Keep command results separate from presentation so a future JSON formatter can
use the same data as the human-readable output. The JSON schema, option syntax
and choice of argument parser remain open.

## Dependency management

Run `make doctor` from the project root, or `/bin/sh scripts/doctor.sh` if Make is
missing. The script reads two build manifests. It checks installed package versions
with `dpkg-query`, then uses `command -v` to locate the required commands on `PATH`.
Minimum version checks are planned.

| Build manifest | What to list |
| --- | --- |
| [dependencies/build.txt](dependencies/build.txt) | One Debian package name per line, such as `build-essential`. |
| [dependencies/build-commands.txt](dependencies/build-commands.txt) | One required command name per line, such as `make` or `g++`. |

When adding a build dependency, list the package and any commands the build needs
in the corresponding files. One package can provide several commands. The script
skips blank lines and fails if either file is missing, unreadable or empty.

`make doctor` colors status labels on terminals where `tput` reports at least
eight colors. `[OK]` is green, `[UNKNOWN]` is yellow, and `[MISSING]` and
`[ERROR]` are red. Package versions and command paths appear in white, including
the surrounding parentheses. Redirected output stays plain, as does the report
when `tput` is unavailable. Run `NO_COLOR=1 make doctor` to disable color.

`make check-build-deps` calls `/bin/sh scripts/doctor.sh --quiet`. It prints nothing
on success. If a dependency is missing, the script prints a short message on standard
error directing you to `make doctor`. Quiet mode preserves the exit status.

Use APT to install development packages on Debian and Ubuntu. Keep package names
separate from command names so the package lists can be used with APT. The following
package manifests are planned. Add a matching `-commands.txt` file as needed.

| Manifest | Contents |
| --- | --- |
| `dependencies/test.txt` | GoogleTest and other test and coverage tools |
| `dependencies/quality.txt` | Clang-Format and Clang-Tidy |
| `dependencies/documentation.txt` | Doxygen and documentation tools |

Use CMake to discover installed libraries with `find_package()` where available and
link them to the targets that use them. Require GoogleTest only when building tests.
Report missing or incompatible dependencies clearly. Configuration, builds and tests
must never silently download, install or upgrade dependencies.

Specify minimum supported versions and verify compatibility on both distributions.
APT may resolve different versions on each. The manifests list requirements and do
not lock the full dependency tree to exact versions.

For [native Debian distribution](README.md#deployment-and-distribution), keep
`debian/control` build requirements consistent with the development manifests.
Declare runtime dependencies separately so installing the daemon brings in the
libraries it needs without requiring the development toolchain.

## Exit codes

### Shell scripts run by Make

All project shell scripts that GNU Make runs must return **0 on success** and
**2 on any failure**, including invalid arguments. This matches the status GNU Make
returns when running a recipe. Explain the cause of a failure in the output.

For example, `scripts/doctor.sh` returns 0 only when every dependency check passes.
A missing dependency, an unreadable or empty manifest, or a failed package query
returns 2. The same codes apply to `--quiet`, `make doctor` and `make check-build-deps`.

### Application CLI

The current CLI uses only 0 and 2. The planned help command follows the same
convention. Reserve 1 and 3 for future checks.

| Code | Meaning |
| --- | --- |
| 0 | The command succeeded, including displaying help or passing all checks. |
| 1 | Checks completed and found a problem. |
| 2 | Invalid command-line usage. |
| 3 | Execution or verification failed. |

## First development milestone

Establish the build and verification workflow first. Then follow the
[initial development priorities](README.md#initial-development-priorities) through one
complete filesystem check for an existing Linux account. Use an explicit path scope,
evaluate the supported access rules and explain the result. Keep collection, policy
evaluation and reporting reusable across the CLI and daemon.

Test both unexpected grants and loss of required access. Include invalid policies,
excluded and missing paths, insufficient inspection privileges and unsupported cases.
An incomplete check cannot establish compliance. Observations never grant authorization.
The initial application reports findings without changing the monitored system.

## Testing

Write automated application tests in C++20 using GoogleTest. Register test cases
with CTest through CMake's GoogleTest integration so failures identify the individual
case. Reserve POSIX shell scripts for development tasks such as checking prerequisites.

| Test type | What to verify |
| --- | --- |
| Unit | Exercise policy and permission logic with controlled inputs, including boundary cases and simulated operating system failures. |
| Integration | Use temporary files, directories and isolated test identities to check actual Linux behavior and interactions between components. |
| End-to-end | Exercise built executables, including CLI output, exit status and daemon startup and shutdown as those interfaces become available. |
| Privileged system | Run cases requiring elevated privileges only in a separate, approved, disposable Linux environment. |

Default tests must run without elevation, real credentials or production services. Never
change production accounts, groups, data or live system configuration. Clean up only
resources created by the test.

### End-to-end CLI tests

Use a reusable C++ helper to launch the executable from the current build directly,
without a shell. Pass arguments individually and capture standard output, standard
error and exit status separately. Keep assertions in the test cases so the expected
behavior is easy to read. Share C++ helpers for temporary files and cleanup where needed.

The cases below describe the [planned CLI](#cli-design). Until help is implemented,
invoking `echoferret` without arguments still writes `Usage: echoferret version\n`
to standard error and returns 2. Update that expectation with the implementation.
Obtain the expected version from CMake's `PROJECT_VERSION`. Compare output exactly,
including the final newline.

| Invocation | Standard output | Standard error | Exit status |
| --- | --- | --- | --- |
| `echoferret version` | Project version followed by a newline | Empty | 0 |
| `echoferret` | General help | Empty | 0 |
| `echoferret help` | Same general help | Empty | 0 |
| `echoferret help version` | Help for `version` | Empty | 0 |
| `echoferret help unknown` | Empty | Unknown command diagnostic | 2 |
| `echoferret unknown` | Empty | Unknown command diagnostic | 2 |
| `echoferret version extra` | Empty | Unexpected argument diagnostic | 2 |

Test that unsupported aliases return 2. When the first command group is added,
verify that invoking it alone matches its explicit help output. Cover valid and
unknown nested help paths without starting the daemon or running the operation.

### Choosing test cases

Assert the expected result for each case. For example, a test of the Unix write bit for
others should include all three modes below.

| Mode | Group can write by mode bit | Others can write by mode bit |
| --- | --- | --- |
| `0644` | No | No |
| `0664` | Yes | No |
| `0666` | Yes | Yes |

With only `0644` and `0666`, a function that checks the group bit by mistake can pass
both tests and exercise both branches. The `0664` case exposes the mistake. Evaluating
an account's effective access requires additional checks beyond these mode bits.

## Coverage policy

Aim for **100% coverage of maintained application code** across the combined unit and
integration suites. End-to-end tests verify the compiled application separately and
do not contribute to these percentages. Measure each objective independently.

| Objective | Target |
| --- | --- |
| Production source files accounted for | 100% |
| Executable lines | 100% |
| Functions | 100% |
| Source-level branch outcomes | 100% |
| Executable source regions, where supported | 100% |
| Application-defined error-handling paths | 100% |

- **Check the inventory.** Enumerate production sources independently of the build and
  coverage report. Include the daemon, CLI, shared code and headers containing executable
  code. Investigate missing files and template implementations used by the application.
  An empty report or a missing source file cannot establish full coverage.
- **Combine execution counts.** Use fresh results from a reproducible coverage build.
  Merge counts before calculating percentages. Never average suite percentages. Run
  sanitizer checks and optimized release verification separately.
- **Review uncovered behavior.** Distinguish compiler-generated cleanup and exception
  paths from decisions and error handlers written by the project. Test explicit failure
  handling even when the underlying operating system error must be simulated. Review
  these cases against the tests as well as the coverage report.
- **Account for exclusions.** Exclude third-party code, standard library implementations,
  generated code and test code from application coverage. Any further exclusion requires
  a documented reason and explicit maintainer approval. Never remove defensive checks,
  weaken assertions or exclude difficult application logic to improve a percentage.

## Source documentation

Use Doxygen comments at the declaration, usually in a header. Document a helper defined
only in a source file beside its definition. Keep one authoritative description of each
contract. Use implementation comments to explain non-obvious algorithms and constraints.

### Required documentation

| Construct | Requirement |
| --- | --- |
| Production source files and headers | Describe each file's purpose with `@file` and a short summary. |
| Namespaces | Document each namespace once. |
| Classes, structures, enumerations and enumeration values | Explain the purpose of each type and the meaning of each value. |
| Functions and methods | Document public, private and internal functions, including helpers. |
| Constructors and destructors | Document explicitly implemented ones, including resource acquisition and release. |
| Parameters, template parameters and non-void results | Describe each with `@param`, `@tparam` and `@return` or `@retval`, as applicable. |
| Constants and member variables | Explain their meaning, units and constraints where relevant. |
| Local variables and lambdas | Add comments where they clarify intent. |
| Tests | Give individual GoogleTest cases descriptive names. Document reusable test helpers. |
| Third-party and generated code | Outside the project's documentation requirements. |

For security-sensitive code, explain applicable privileges, ownership and lifetimes,
side effects, failure conditions, exceptions, thread safety and blocking behavior.
Describe which security contexts are supported and what limits the accuracy of a result.

For example, a declaration for the mode-bit check above could read as follows.

```cpp
/**
 * @brief Checks whether the Unix write bit for others is set.
 *
 * @param[in] mode File mode obtained from filesystem metadata.
 * @return True if the write bit for others is set.
 *
 * @note This test alone cannot establish an account's effective access.
 */
bool has_other_write_bit(mode_t mode);
```

### Verification

Documentation checks must **fail on any Doxygen warning**. Check private members,
file-local helpers and anonymous namespaces as well as public declarations. Enable
diagnostics for undocumented declarations and enum values, missing or incomplete
parameter and return documentation, invalid commands and mismatched parameter names.

Verify enforcement with disposable examples that deliberately omit or corrupt
documentation. Record which requirements need additional checks or human review.
Reviewers must check that the documented behavior, limitations and failure conditions
match the implementation. A warning-free run alone cannot establish accuracy.

Keep documentation verification separate from HTML generation. Write generated
reference files to the build directory and keep them out of version control.

## Decisions still open

### Development environment

- Confirm minimum Debian and Ubuntu releases, compiler and CMake versions. GCC is a
  candidate for the primary compiler. A Clang build could provide additional verification.
- Select the coverage tool after comparing source-level branch reporting and template
  coverage. Candidates include LLVM source-based coverage and GCC with gcov and gcovr.
- Choose tool versions, formatting and naming conventions, lint rules and compiler
  warning policy. The zero-warning requirement above applies to documentation.
- Choose mocking tools and sanitizer configurations. GoogleMock remains a candidate.

### Application design

After the basic infrastructure is in place, revisit how collection status, policy
evaluation and finding lifecycle relate. One case to work through is an open violation
followed by a check that can no longer inspect the path.

Before implementing the relevant components, agree on policy format and precedence,
the supported account-access model, privilege boundaries, persistent state and the
interaction between the daemon and CLI. Record decisions and their rationale here
as they are made.
