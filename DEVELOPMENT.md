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
| Application tests | C++20 and GoogleTest | Write all four [test types](#test-types-and-execution) in the same language as the application. |
| Mocking | GoogleMock | Verify which calls a component makes and control the results its dependencies return. |
| Test discovery and execution | CTest | Use CMake's GoogleTest integration to discover and run individual tests. |
| Formatting | Clang-Format | Apply a consistent style to C++ source files and headers. |
| Static analysis | Clang-Tidy | Detect likely defects and enforce agreed coding conventions. |
| Source documentation | Doxygen | Check documentation during development and generate a browsable reference. |

The initial architecture target is x86-64. The CLI build requests CMake 3.13 or
newer. Test builds require CMake and CTest 3.20 or newer to use
[`ctest --test-dir`](https://cmake.org/cmake/help/v3.20/manual/ctest.1.html).
Minimum supported distribution versions remain open pending verification.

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

## Project layout

Group production code under `src/` by responsibility. Keep related files
together and add subdirectories as components grow. For example, filesystem
collection belongs under `src/collectors/` and policy evaluation belongs under
`src/policy/`. Create directories when they have content.

Keep `src/version.hpp.in` at the source root because the CLI and future daemon
share the project version.

Keep reusable code with its component, even when CMake builds it as a static
library. We do not need separate top-level `libs/` or `include/` directories.
The [parser configuration](src/cli/parser/CMakeLists.txt) builds the
`cli_parser` static library. The tests link it directly. Link it to
`echoferret_cli` when the CLI starts using the parser. Keep the parser
independent of Echo Ferret commands and services so another application
can reuse it later.

### File and directory names

Use lowercase `snake_case` for C++ file base names and project directories.
Give each file one cohesive responsibility. Related declarations
can share a file, as `CliResult` and `run_cli()` do in `cli.hpp`. When a file
centers on a single class or structure, derive its name from the PascalCase
type name, as in `CommandRegistry` and `command_registry.hpp`.

Choose names that are clear in editor tabs and search results. For example,
`show_policy.cpp` and `show_finding.cpp` distinguish two commands without
repeating their entire paths. Use singular names for individual concepts or
subsystems (`policy.hpp`, `parser/`) and plural names for collections
(`commands/`, `collectors/`). Prefer specific names over `utils` or `misc`.

| File | Convention | Example |
| --- | --- | --- |
| C++ header and implementation | Keep `.hpp` and `.cpp` files together with matching base names | `command_registry.hpp`, `command_registry.cpp` |
| C++ test | Append the [test type](#test-types-and-execution) and `.test.cpp` | `command_registry.unit.test.cpp` |
| Generated file template | Append `.in` to the output filename | `version.hpp.in` |
| Shell script or dependency manifest | Use lowercase kebab-case | `doctor-fix.sh`, `build-commands.txt` |
| Reusable CMake module | Use PascalCase with `.cmake` | `CompilerWarnings.cmake` |

Headers defining types or constants can stand alone. Entry points such as
`main.cpp` and private implementations may omit a header. Reserve `.c`
and `.h` for C code. Preserve established filenames such as `CMakeLists.txt`,
`GNUmakefile`, `README.md`, `DEVELOPMENT.md`, `LICENSE`, `Doxyfile`,
`.clang-format` and `.clang-tidy`.

### C++ namespaces

Use lowercase `snake_case` and the nested declaration syntax
`namespace echoferret::cli`. Group declarations by logical component. A
directory such as `src/cli/commands/` can share `echoferret::cli` with the
rest of the CLI. Add a nested namespace when it clarifies a distinct
responsibility. Prefer descriptive type names such as `CliResult` and
`CommandRegistry` that remain clear inside their namespace.

| Namespace | Responsibility |
| --- | --- |
| `echoferret` | Application-wide declarations such as `echoferret::version` |
| `echoferret::cli` | CLI behavior, command handlers and presentation |
| `echoferret::test` | Shared test helpers and mocks, distinct from GoogleTest's `::testing` |
| `cli_parser` | Independent parser API, reusable outside Echo Ferret |

[`cli.hpp`](src/cli/cli.hpp) declares `run_cli()` and `CliResult` in
`echoferret::cli`. Keep `main()` in the global namespace and `version`
in `echoferret`.

Use anonymous namespaces in `.cpp` files for file-local helpers and test-local
declarations. Keep anonymous namespaces out of shared headers. Prefer explicit
qualification and avoid broad `using namespace` directives. Use individual
`using` declarations or namespace aliases in a narrow scope when they improve
readability.

### Test files

Mirror the source components under `tests/`. Keep all test types for a
component together. Use one test file per implementation file per test type
by default. Split or group tests by behavior when that makes them easier to
follow. The [filename suffix](#test-types-and-execution) identifies the type.

Keep development script tests under `tests/scripts/`. Keep mocks, data and
helpers local to the tests that use them. Move shared ones to `tests/mocks/`,
`tests/fixtures/` and `tests/helpers/` respectively as needed.

| Source | Test |
| --- | --- |
| [`src/cli/cli.cpp`](src/cli/cli.cpp) | [`tests/cli/cli.unit.test.cpp`](tests/cli/cli.unit.test.cpp) |
| [`src/version.hpp.in`](src/version.hpp.in) | [`tests/version.unit.test.cpp`](tests/version.unit.test.cpp) |
| [`scripts/doctor.sh`](scripts/doctor.sh) | [`tests/scripts/doctor-fix.sh`](tests/scripts/doctor-fix.sh) |

## CMake organization

The [root CMake configuration](CMakeLists.txt) defines the CLI executable
and its static library. It loads the [test configuration](tests/CMakeLists.txt)
only when `BUILD_TESTING` is enabled.

- Keep a single `project()` declaration in the root. Manage version requirements,
  project metadata, shared C++ settings, build options and version header
  generation there. When `BUILD_TESTING` is enabled, check the testing version
  requirement and call `enable_testing()` before `add_subdirectory(tests)`.
- Let `tests/CMakeLists.txt` handle test targets, classification, CTest
  registration and [privileged test isolation](#test-types-and-execution).
  Confine GoogleTest and GoogleMock discovery and linkage to test builds.
- Add a component's own `CMakeLists.txt` through `add_subdirectory()` when it
  has enough build logic to manage independently, as `cli_parser` does.
  Ordinary source folders can share their parent's configuration.
- Set include paths, compile features, definitions and dependencies on the
  targets that need them. Use `PRIVATE` for implementation details and `PUBLIC`
  for requirements consumers also need. Extract shared build functions into
  `cmake/` modules as reuse warrants. Keep developer commands in `GNUmakefile`.
- Preserve executable paths when moving target definitions. Keep the CLI at
  `build/echoferret` for ordinary builds and retain `build-test/echoferret`
  and `build-test/echoferret_tests` for test builds. Set
  `RUNTIME_OUTPUT_DIRECTORY` where needed. From a subdirectory, use
  `PROJECT_BINARY_DIR` to locate `version.hpp` in the build root.

### Source registration and test discovery

List production and test sources explicitly in CMake. Avoid `file(GLOB ...)`
and `file(GLOB_RECURSE ...)` for source discovery. Explicit lists make changes
to target membership reviewable and help keep privileged tests out of the
default build. Declare dependencies and test classifications explicitly too.

Keep `gtest_discover_tests()` for individual GoogleTest cases. Adding a new
test file requires updating the appropriate CMake target. Adding a `TEST()`
case to an existing file requires no change to its source list.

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

The available commands are `help`, `doctor`, `doctor fix`, `check-build-deps`,
`check-test-deps`, `build` and [`test`](#testing). The remaining commands below
are planned.

| Command | Purpose |
| --- | --- |
| `make help` | List available commands and their purposes. |
| `make doctor` | Check all development dependencies without changing the system. |
| `make doctor -- --build` | Check only build packages and commands. |
| `make doctor -- --test` | Check only test packages and commands. |
| `make doctor fix` | Offer to install missing development packages after confirmation. |
| `make doctor fix -- --test` | Limit the installation offer and recheck to test dependencies. |
| `make check-build-deps` | Check build dependencies quietly before building. |
| `make check-test-deps` | Check both build and test dependencies quietly before testing. |
| `make configure` | Configure the development build with CMake. |
| `make build` | Configure as needed and compile the application. |
| `make debug` | Build with debugging information. |
| `make release` | Build optimized executables locally. |
| `make run` | Run the development build locally. |
| `make test` | Build in `build-test/` and run the default suite through CTest. Only unit, integration and end-to-end tests belong in this suite. |
| `make test-unit` | Run the unit tests. |
| `make test-int` | Run the integration tests. |
| `make test-e2e` | Run a small set of representative workflows against the assembled application. |
| `make test-priv` | Run privileged tests only in an explicitly approved, isolated environment. |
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
and defer a `--version` alias. The command groups, options and values below
illustrate the planned syntax.

### Commands and help

Organize related operations under nested subcommands. Use one explicit help
interface, `echoferret help [<command> [<subcommand>...]]`. The words after
`help` follow the same path through the command hierarchy as the command itself.
This keeps help handling in one place and leaves positional arguments unambiguous.
Do not add `-h`, `--help` or a trailing `help` alias.

- Running `echoferret` or `echoferret help` displays the same general help.
- Running `echoferret help version` describes how to use the version command.
- A command that only groups subcommands displays its own help when invoked
  alone. For example, if we add a `policies` group, `echoferret policies` and
  `echoferret help policies` would both list its subcommands. A request such as
  `echoferret help policies validate` would describe the nested operation.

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

Each [`CommandDefinition`](src/cli/parser/command_definition.hpp) stores its
immediate subcommands in declaration order for help listings. The
`subcommands` vector defaults to empty, which identifies an executable
command. A nonempty `subcommands` vector identifies a group. After a group
name, the parser can always treat the next word as a subcommand name.

Keep definitions as data. Declare [positional arguments](#positional-arguments)
in the order users supply them and [options](#option-definitions) in help listing order.
Keep execution handlers in a separate registry owned by the application.
This lets the parser work with any supplied command hierarchy, including
test fixtures with no handlers.

#### Shared value definitions

[`value_definition.hpp`](src/cli/parser/value_definition.hpp) defines
`ValueType` and `ValueDefinition`. Each
[`ArgumentDefinition`](src/cli/parser/argument_definition.hpp) stores a
`ValueDefinition` in its `value` field. Even an optional positional argument
needs a value definition so the parser knows how to convert it when supplied.

| `ValueDefinition` field | Type | Default |
| --- | --- | --- |
| `type` | `ValueType` | `ValueType::String` |
| `allowed_values` | `std::vector<std::string>` | Empty vector |

`convert_argument_value()` takes a `ValueDefinition` and the input text.
The caller handles names, presence and ordering. Positional arguments,
scalar options and collection elements share the same
[conversion rules](#argument-types-and-validation) and enumeration checks.

#### Option definitions

`CommandDefinition::options` stores a `std::vector<OptionDefinition>` in help
listing order and defaults to an empty vector. Only executable commands may
declare options. `validate_commands()` checks [option definitions](#option-definition-validation).

Each command explicitly lists the options it accepts. Reuse definitions
across commands by including them in each list. There is no inheritance.

Use one [`OptionDefinition`](src/cli/parser/option_definition.hpp) for all
three kinds. Store the `name` without the `--` prefix and include a
`summary` for help. Default `kind` to
`OptionKind::Flag` and leave the `std::optional<ValueDefinition>` field
`value` empty. Validate the following combinations when checking the registry.

| `OptionKind` | `value` | Input consumed after the option name | Example |
| --- | --- | --- | --- |
| `Flag` | Prohibited | None | `--verbose` |
| `Scalar` | Required | One token converted to the declared type | `--format json` |
| `Collection` | Required | One token split into [typed elements](#collection-values) | `--severity moderate,severe` |

`OptionDefinition` has no `required` field. The application decides which
options must be present and which combinations are permitted. Once a user
supplies a scalar or collection option, the parser requires its value.

### Command definition validation

Validate the registry separately from parsing user input. Check the
[naming rules](#naming-conventions) at every level and require unique names
among siblings, including at the root. The same name can appear under
different parents.

[`validate_commands()`](src/cli/parser/command_validation.hpp) returns
all [definition errors](src/cli/parser/definition_error.hpp) in deterministic
order so developers can correct them together. An empty list means validation
succeeded. The reusable validator accepts empty summaries. Echo Ferret's
application tests should require a nonblank summary for every command,
group, positional argument and option so help listings are complete.

Visit definitions in depth-first pre-order, following declaration order
among siblings. Report every applicable error on a definition before
visiting its children. Keep the following order so diagnostics follow the
source and tests can compare the complete error vector directly.

1. Report `InvalidCommandName` if the name violates the naming rules.
2. Check for an exact, case-sensitive match with any earlier sibling,
   even if the name is invalid. Report `DuplicateCommandName` once for
   each occurrence after the first.
3. For a group, report `ArgumentsOnCommandGroup` once if it declares
   positional arguments, then `OptionsOnCommandGroup` once if it declares
   options.
4. Check each [argument definition](#positional-argument-validation) in
   declaration order, even on a group.
5. Check each [option definition](#option-definition-validation) in
   declaration order, even on a group.
6. Visit all subcommands, even under invalid or duplicate parents, before
   moving to the next sibling. Return errors in traversal order without
   sorting them afterward.

Each error records two paths of equal length. `command_path` preserves the
names as declared. `command_index_path` records the corresponding zero-based
indices, starting in the root registry. Each subsequent index selects a
child in the previous definition's `subcommands` vector.

For example, suppose the first two root definitions are both named
`policies` and each has a single child named `Show`. The two children
have identical names, but their index paths identify distinct definitions.
The expected errors appear in this order.

| Error code | `command_path` | `command_index_path` |
| --- | --- | --- |
| `InvalidCommandName` | `{"policies", "Show"}` | `{0, 0}` |
| `DuplicateCommandName` | `{"policies"}` | `{1}` |
| `InvalidCommandName` | `{"policies", "Show"}` | `{1, 0}` |

#### Positional argument validation

For each argument, `validate_commands()` reports all applicable errors in
the following order before moving to the next argument.

1. Report `InvalidArgumentName` for a name that violates the
   [naming rules](#naming-conventions).
2. Report `DuplicateArgumentName` for each exact, case-sensitive repeat
   within the same command, even if the name is invalid.
3. Report `RequiredArgumentAfterOptional` for each required argument
   following any optional argument.
4. Report `MissingAllowedValues` for an enumeration with an empty
   `allowed_values` list or `UnexpectedAllowedValues` for a non-enumeration
   with a nonempty list.
5. For enumerations, check each value in declaration order. Report
   `EmptyAllowedValue` for an empty string, then `DuplicateAllowedValue`
   for each exact repeat after the first. Both apply to a repeated empty
   string.

Positional enumeration values may be any nonempty strings. Compare them without
trimming or changing case. For example, `"JSON"`, `"json"` and `"read/write"`
are three distinct valid choices.

#### Option definition validation

For each option, `validate_commands()` accepts empty summaries and reports
all applicable errors in this order.

1. Report `InvalidOptionName` if the stored name violates the
   [naming rules](#naming-conventions). Both `""` and `"--verbose"` are
   invalid. Store `"verbose"` instead.
2. Report `DuplicateOptionName` for each exact, case-sensitive repeat
   within the command, even across option kinds or for invalid names.
   Different commands may reuse a name.
3. Report `OptionNameConflictsWithArgument` once per option whose name
   exactly matches a positional argument on the same command. For example,
   declaring both a positional `format` and an option `--format` makes
   references to `format` ambiguous.
4. Report `UnexpectedOptionValueDefinition` for a flag with a `value`, or
   `MissingOptionValueDefinition` for a scalar or collection without one.
   If a definition is present, continue checking it even on a flag.
5. Report `UnsupportedCollectionType` for a collection of `String` values.
   Collections support `Integer`, `UnsignedInteger`, `Float`, `Boolean`
   and `Enumeration`.
6. Reuse the [positional argument checks](#positional-argument-validation)
   for `allowed_values`. For each collection enumeration choice, check
   for emptiness and duplicates first, then
   report `InvalidCollectionAllowedValue` once if it contains a comma or
   leading or trailing ASCII whitespace. [Splitting and trimming](#collection-values)
   would change these choices. Internal spaces such as `"very high"` are
   valid. Scalar enumerations preserve commas and surrounding whitespace.

#### Definition error locations

Keep both command paths on every error. The three optional indices in
`DefinitionError` are zero-based. A name conflict points to the option
that reused the positional argument's name.

| Error location | `argument_index` | `option_index` | `allowed_value_index` |
| --- | --- | --- | --- |
| Command or group, including placement errors | Absent | Absent | Absent |
| Argument or its list as a whole | Position in `arguments` | Absent | Absent |
| Option or its list as a whole | Absent | Position in `options` | Absent |
| Argument enumeration choice | Position in `arguments` | Absent | Position in `allowed_values` |
| Option enumeration choice | Absent | Position in `options` | Position in `allowed_values` |

### Parser results and dispatch

Treat parsing as a pure function of read-only command metadata and the argument
sequence after the executable name. The same inputs must produce the same
result. Parsing has no side effects and requires no console, filesystem,
daemon or application state.

[`parse()`](src/cli/parser/parser.hpp) takes the command definitions and
argument views by const vector reference to avoid copying either collection.
The parser resolves case-sensitive command paths, including groups invoked
alone, and converts positional arguments for executable commands. An empty
argument list succeeds with an empty path. After positional arguments, the
parser accepts flags, scalar options and collection options declared on
the selected command in any order.
The CLI still uses its own argument checks. Once integrated, it will interpret
an empty path as a request for general help.

Return a [`ParseResult`](src/cli/parser/parse_result.hpp), an alias for
`std::variant<ParsedCommand, ParseError>`. Tests can compare the entire
result directly, including which of the two alternatives it holds.

- **Parsed command** — [`ParsedCommand`](src/cli/parser/parsed_command.hpp)
  stores the ordered command path and typed positional arguments keyed by
  their declared names. Its three option containers default to empty.
  Record only supplied options, using their declared names without `--`.
  The application applies defaults.
- **Parse error** — Stop at the first error. Later arguments may depend on a
  command the parser could not resolve. For command lookup errors and unexpected
  arguments, return a [`ParseError`](src/cli/parser/parse_error.hpp) with a
  machine-readable code and the zero-based index of the offending argument,
  excluding the executable name. Keep raw input out of the error object.
  The CLI handles diagnostic wording and exit codes.

| `ParsedCommand` field | Type | Meaning |
| --- | --- | --- |
| `flags` | `std::unordered_set<std::string>` | Presence only, independent of input order. |
| `scalar_options` | `std::map<std::string, ArgumentValue>` | One typed value per supplied scalar option. |
| `collection_options` | `std::map<std::string, std::vector<ArgumentValue>>` | Typed elements in input order, even for a single element. |

With the test registry, parsing `policies show 20 --verbose --format json`
produces the following result.

| Field | Expected data |
| --- | --- |
| `command_path` | `["policies", "show"]` |
| `positional_arguments` | `id` is the integer `20` |
| `flags` | The set contains `verbose` |
| `scalar_options` | `format` is the string `"json"` |
| `collection_options` | Empty |

The CLI handles the result. It formats errors, selects the process exit code
and dispatches validated commands to their handlers. Keep help behavior in the
application so the parser needs no knowledge of Echo Ferret commands. The help
handler uses the shared registry to resolve the requested topic.

### CLI application and entry point

The executable and GoogleTest both call `echoferret::cli::run_cli()` from the
`echoferret_cli` static library. It accepts the arguments after the executable
name and returns a `CliResult` containing `exit_code`, `stdout_text` and
`stderr_text`. It currently handles `version` and usage errors. The planned
parser will supply structured data for command dispatch.

Keep `main()` limited to passing arguments to the application, writing the
returned text to `std::cout` and `std::cerr`, and returning the exit code.
Keep validation, command selection, business logic, formatting and error
handling in independently testable functions.

When a command needs an application service, pass that dependency to the
handler so production code can supply the real service and unit tests can
supply a mock. Introduce dependencies as commands need them. The `version`
command needs no service.

### Naming conventions

Use lowercase ASCII kebab-case for command, subcommand, positional argument
and option names. Each name must match `^[a-z][a-z0-9]*(-[a-z0-9]+)*$`.
For options, check the name after `--`. Prefer complete, recognizable
words and established abbreviations such as `config` or `dns`.

- Use nouns for resource groups and verbs for operations. Prefer a hierarchy
  such as `policies validate` over `validate-policy`. Reserve hyphens for
  concepts that naturally use multiple words, such as `file-integrity`.
- Use plural names for collections (`users`, `policies`) and singular names for
  a single logical resource (`config`). Base this choice on how many instances
  the application supports, even if only one is currently configured.
- Give each option one descriptive long name. Use nouns for options that take
  values (`--config-file`) and generally affirmative names for flags (`--include-resolved`).
  Use the same name and meaning across commands. Distinguish exact matches
  (`--severity`) from bounds (`--min-severity`, `--max-depth`).
- Include measurement units in the value, as in `--timeout 30s`. Define the
  accepted units when introducing each measurement.

### Argument parsing

Write a small parser using the C++20 standard library. Reuse command lookup for
help and execution without adding a parser dependency.

```text
echoferret <command> [subcommands] [positional arguments] [options]
```

For invocations with a command, resolve the full command path first, then
consume positional arguments in order.
Options and flags can appear in any order after the last positional argument.
For example, `echoferret findings show 123 --format json --verbose` places the
finding ID before both options. Once options begin, no further command names or
positional arguments are allowed.

- Match command names, option names and enumerated values case-sensitively.
  Preserve the original spelling and capitalization of strings and paths.
- Accept only long options. Reject short forms such as `-v`, aliases and
  equals-separated forms such as `--format=json`.
- Use metadata to distinguish flags, which take no value, from scalar and
  collection options, which consume one separate argument, as in `--format json`.
  Reserve every argument beginning with `--` for options. In `--format --verbose`,
  report a missing value for `--format`. A single leading hyphen can be part of
  a value such as `-10` if the declared type permits it.
- Allow each option or flag at most once per invocation. Reject a second
  occurrence even if its value matches the first. This catches mistakes that
  silently overriding a value would hide.

Validate all input before invoking the requested operation. On a usage error,
the CLI writes a diagnostic to standard error and returns 2. Identify the
offending argument or option without exposing sensitive values.

#### Option parsing errors

[`ParseError`](src/cli/parser/parse_error.hpp) defines the following errors.
The parser reports only the first error. Count `argument_index` from zero
after the executable name. For a collection,
`element_index` starts at zero within the value token and counts empty
elements. Leave unrelated fields empty.

| Error code | When to report it | Token at `argument_index` |
| --- | --- | --- |
| `UnknownOption` | A well-formed option is absent from the selected command. | Unknown option |
| `InvalidOptionSyntax` | The option uses unsupported syntax such as `--format=json`. | Malformed option |
| `DuplicateOption` | A flag or option repeats. Check before consuming its value. | Second occurrence |
| `MissingOptionValue` | Input ends or the next token begins with `--`. | Option missing its value |
| `InvalidOptionValue` | A scalar or collection element fails conversion or enumeration matching. | Value token |
| `EmptyCollectionElement` | An element is empty after trimming. | Collection value token |
| `DuplicateCollectionElement` | An element repeats an earlier typed value after conversion. | Collection value token |

Set `option_name` to the declared name without `--` for a recognized option.
Leave it empty for unknown or malformed options. Reserve `argument_name`
for positional arguments. Set `expected_type` only for conversion failures.
Include `element_index` for invalid, empty or duplicate elements, pointing
to the second occurrence for a duplicate. A misplaced positional token
after options begin still produces `UnexpectedArgument`.

For example, `echoferret findings list --limit --verbose` would report
`MissingOptionValue` at index `2` for `limit`. With
`echoferret findings list --severity low,banana,high`, an enumeration
that excludes `banana` would produce `InvalidOptionValue` with
`argument_index = 3`, `option_name = "severity"`,
`expected_type = ValueType::Enumeration` and `element_index = 1`.

### Flag handling

The parser stores supplied flag names in `ParsedCommand::flags` as a
`std::unordered_set<std::string>`. Flag order has no meaning. A second
occurrence produces `DuplicateOption` at the repeated token's index.

The application checks presence with expressions such as
`flags.contains("verbose")` and decides what each flag does. The parser
keeps `no-output` intact and gives the `no-` prefix no special meaning.

| Example input | Parser result |
| --- | --- |
| `--verbose --no-output` | The flag set contains `verbose` and `no-output` |
| `--no-output --verbose` | The same flag set |
| `--verbose false` | `UnexpectedArgument` at `false` because flags take no value |
| `--enabled false` | The scalar option `enabled` holds Boolean `false`. |

### Positional arguments

`CommandDefinition::arguments` stores positional arguments in declaration
order as a `std::vector<ArgumentDefinition>`. It defaults to an empty vector,
so commands such as `version` can omit it. Each
[`ArgumentDefinition`](src/cli/parser/argument_definition.hpp) needs a name.
Declaring `{.name = "path"}` uses the following defaults, including those
from the [shared value definition](#shared-value-definitions).

| Field | Default | Meaning |
| --- | --- | --- |
| `summary` | Empty string | Short description for help listings. |
| `required` | `true` | Set to `false` for an optional argument. |
| `value.type` | `ValueType::String` | Preserve the supplied text. |
| `value.allowed_values` | Empty vector | For an enumeration, supply accepted spellings in help listing order. |

Validate definitions with `validate_commands()` before parsing user input.
Only executable commands may declare positional arguments. There is no
fixed limit on their number, and all may be optional.
See [positional argument validation](#positional-argument-validation)
for the registry checks and error order.

After resolving the full command path, consume one input per definition
from left to right. Stop at the end of the input or the first token beginning
with `--`. Report the first missing required argument as `MissingRequiredArgument`
with its declared name and no input index. If conversion fails, return
`InvalidArgumentValue` with the name, expected type and zero-based input
index, excluding the executable name. Never skip an optional argument to
try a later definition. Report the first extra value as `UnexpectedArgument`.

The following examples assume a command with integer arguments
`<first> <second> [third] [fourth]` and a registered `--verbose` flag.

| Input after the command path | Expected result |
| --- | --- |
| `1 --verbose` | Missing required argument `second` |
| `1 2 --verbose` | Store `first = 1` and `second = 2`, then process the flag |
| `1 2 4 --verbose` | Store `4` as `third`, omit `fourth`, then process the flag |
| `1 2 3 4 5` | Unexpected argument `5` |

Store converted values by their declared names in
`ParsedCommand::positional_arguments` using `std::map<std::string, ArgumentValue>`.
An omitted optional argument has no entry in the map.

### Argument types and validation

Use the same scalar types for positional arguments and options that take
values. `ArgumentValue` is a `std::variant` with the five storage types
below. `String` and `Enumeration` both store a `std::string`.

| `ValueType` | C++ storage | Accepted input |
| --- | --- | --- |
| `String` | `std::string` | Preserve the supplied text, including case, whitespace, punctuation and commas. |
| `Integer` | `std::int64_t` | Signed decimal integers such as `-42`, `0` and `42`. |
| `UnsignedInteger` | `std::uint64_t` | Decimal integers with no sign, including zero. |
| `Float` | `double` | Finite decimal values, including `42`, `-0.5` and scientific notation such as `1e6`. |
| `Boolean` | `bool` | Exactly `true` or `false`, as in `--enabled false`. |
| `Enumeration` | `std::string` | An exact, case-sensitive match from the definition's `allowed_values`, also available for help listings. |

Use `std::from_chars()` for numeric conversion. Require successful conversion
of the entire token within the storage type's range. Accept leading zeros
as decimal (`0042` means `42`). Reject a leading `+`, surrounding whitespace,
hexadecimal notation, trailing characters and out-of-range values. Reject
fractions and exponents for integers. Reject non-finite floating-point
values, including `NaN` and `Infinity`.

The parser checks syntax, representability and membership in declared
enumerations. The consuming application enforces domain rules, including
minimum and maximum values. For example, `70000` fits an `UnsignedInteger`,
but the application must reject it as a port number. Keep application limits
out of parser metadata.

### Collection values

Option metadata determines whether a value is a scalar or a collection. Preserve
commas in scalar strings such as `--output-file "Reports, 2026.csv"`. Restrict
collections to the [supported element types](#option-definition-validation)
so commas always separate elements. Collections of arbitrary strings and
paths remain deferred.

[`convert_collection_value()`](src/cli/parser/collection_conversion.hpp) processes
elements from left to right using `convert_argument_value()`. It returns the
complete vector or the first error code and element index. The parser adds
the option name, value token index and, for conversion failures, expected type.

1. Accept one element or a comma-separated list in a single argument. Quote the
   whole value in the shell if it contains spaces, as in `--severity "moderate, severe"`.
2. Split on commas and trim ASCII whitespace around each element. Reject empty or
   whitespace-only elements, including those created by leading or trailing commas.
3. Convert and validate each element according to its declared type. Reject
   duplicates by comparing the resulting typed values. Identify the option and
   the duplicate value when safe to display it. Preserve the order of valid elements.

### Output

Send requested results to standard output and diagnostics to standard error.
Keep terminal formatting consistent across commands. Detect color support,
respect `NO_COLOR` and keep redirected output plain. Always convey status in text
so the output remains meaningful without color.

Keep command results separate from presentation so a future JSON formatter can
use the same data as the human-readable output. The JSON schema remains open.

## Dependency management

Run `make doctor` from the project root to check all development dependencies.
Use `--build` or `--test` to limit the report to one group. Both flags together,
as in `make doctor -- --test --build`, check both groups. The standalone `--`
ends Make's own option processing. The Makefile forwards the selected flags to
the script. These checks never start a build or run tests.

If Make is missing, run `/bin/sh scripts/doctor.sh` directly. Pass the same flags
without the separator, for example `/bin/sh scripts/doctor.sh --build`.
The script names each group's manifests explicitly. It checks package status
and reports versions with `dpkg-query`, then uses `command -v` to locate commands
on `PATH`. Minimum version checks are planned.

| Build manifest | What to list |
| --- | --- |
| [dependencies/build.txt](dependencies/build.txt) | One Debian package name per line, such as `build-essential`. |
| [dependencies/build-commands.txt](dependencies/build-commands.txt) | One required command name per line, such as `make` or `g++`. |

When adding a build dependency, list the package and any commands the build needs
in the corresponding files. One package can provide several commands. The script
skips blank lines and reports missing, unreadable or empty manifests as errors.
It continues checking the remaining selected manifests and returns 0 only if
all selected checks pass. Any failure returns 2.

`make doctor` uses color on terminals where `tput` reports at least eight colors.
Section headings are cyan and bold where supported.
`[OK]` is green, `[UNKNOWN]` is yellow, and `[MISSING]` and
`[ERROR]` are red. Package versions and command paths appear in white, including
the surrounding parentheses. Redirected output stays plain, as does the report
when `tput` is unavailable. Run `NO_COLOR=1 make doctor` to disable color.

`make check-build-deps` calls `/bin/sh scripts/doctor.sh --build --quiet`. It prints nothing
on success. If a dependency is missing, the script prints a short message on standard
error directing you to `make doctor`. Quiet mode preserves the exit status.

### Test dependencies

The test manifests supplement the build manifests. GoogleTest is a library linked
into test executables. CTest runs the tests and comes with the existing `cmake` package.

| Test manifest | Additional requirement |
| --- | --- |
| [dependencies/test.txt](dependencies/test.txt) | `libgtest-dev` provides GoogleTest headers and libraries. |
| [dependencies/test-commands.txt](dependencies/test-commands.txt) | `ctest` must be available on `PATH` to run the suite. |

`make check-test-deps` runs `/bin/sh scripts/doctor.sh --build --test --quiet`.
A missing GoogleTest package stops `make test` before configuration.
`make build` checks only the build group and sets `BUILD_TESTING=OFF` in
`build/`. Testing is also off by default when configuring CMake directly.

GoogleMock is the project's mocking framework. The current version test
needs only GoogleTest. Add GoogleMock to the test dependencies and link it
to the relevant test target when the first test needs a mock.

### Installing missing packages

When a completed check finds missing packages, `make doctor` prints a reminder
to run `make doctor fix`.

Run `make doctor fix` as your regular user to check all groups and offer to
install missing packages. Use `make doctor fix -- --build` or
`make doctor fix -- --test` to select one group. If Make is missing, run
`/bin/sh scripts/doctor.sh --fix --build` to bootstrap the build tools.
The script rejects combining `--fix` with `--quiet`.

The script lists each confirmed missing package once in the proposed
`sudo apt install --no-remove --no-upgrade` command. Review the command at
the `[y/N]` prompt. Only `y` or `yes` (case-insensitive) proceeds. Enter, end of
input or any other answer cancels before invoking `sudo` and returns 2.
The usual sudo and APT prompts still apply. Review APT's plan for additional
dependencies. Doctor never runs an update or a general upgrade.

Use plain Debian package names in the package manifests. Options, paths,
version selectors and trailing removal markers (`-`) are invalid. A missing or
empty manifest, an invalid package name or an uncertain package status blocks
installation. A missing command alone never supplies a package name to APT.

After APT succeeds, doctor checks the same groups again once. If all checks
already pass, it skips the prompt and installation. An installation failure
or any unresolved check returns 2. Inspect the reported paths if a command
remains missing after its package is installed.

Run `sh tests/scripts/doctor-fix.sh` from the project root to check the prompt,
cancellation and recheck using temporary stand-ins for `sudo` and `dpkg-query`.
The test never runs APT or requires elevated privileges.

### Additional dependencies

The following package manifests are planned. Add a matching `-commands.txt`
file as needed.

| Manifest | Contents |
| --- | --- |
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

Run `make test` from the project root. It checks both dependency groups,
configures `build-test/` with `BUILD_TESTING=ON` and builds `echoferret` and
`echoferret_tests`. CMake finds the installed GoogleTest library and registers
each test with CTest using `gtest_discover_tests()`. CTest prints details for
failed tests. If a test fails or no tests are discovered, `make test` returns 2.

The first test, [`VersionTest.MatchesProjectVersion`](tests/version.unit.test.cpp),
compares the generated `echoferret::version` string with `EXPECTED_VERSION`,
which CMake supplies directly from `PROJECT_VERSION` when compiling the test.
This checks header generation without running the CLI. We verified clean and
incremental test builds on Ubuntu 24.04.4 LTS with CMake and CTest 3.28.3,
G++ 13.3.0 and GoogleTest 1.14.0.

Write automated application tests in C++20 using GoogleTest. Register test cases
with CTest through CMake's GoogleTest integration so failures identify the individual
case. Reserve POSIX shell scripts for development tasks such as checking prerequisites.

### Test types and execution

Assign each C++ test file exactly one type. If a test needs elevated
privileges, classify it as `priv` even if it exercises a complete workflow.

| Type | Filename | What to verify |
| --- | --- | --- |
| Unit | `<component>.unit.test.cpp` | Test parsing, formatting, policy and permission logic with controlled inputs. Cover boundary cases and simulate failures, including operating system errors. |
| Integration | `<component>.int.test.cpp` | Verify real interactions and side effects using isolated resources such as temporary files, databases and test identities. |
| End-to-end | `<component>.e2e.test.cpp` | Exercise a few key paths through the assembled application, such as a policy lookup or daemon startup and shutdown. |
| Privileged | `<component>.priv.test.cpp` | Verify behavior that requires elevation, such as access checks across isolated test accounts. |

`make test` runs the version, CLI and parser tests with the CTest label `unit`.
As the suite grows, explicitly include only `unit`, `int` and `e2e` in
the default run. The individual `make test-*` commands are planned.

**Only `make test-priv` may run privileged tests.** Build them in a separate
executable and keep them out of default CTest discovery. Never run them
through `make test`, `make check` or `make coverage`, even when the caller
has elevated privileges. Run privileged tests only in an explicitly approved,
isolated, disposable Linux environment.

Default tests must run without elevation, real credentials or production services. Never
change production accounts, groups, data or live system configuration. Clean up only
resources created by the test.

### CLI parser tests

Unit-test the [argument parser](#argument-parsing) with controlled command metadata.
Compare the complete [structured result](#parser-results-and-dispatch) in memory,
including value types and any unexpected fields. For example, use a test-only
`policies show` definition to exercise the example above without implementing
policy lookup. Check structured errors independently of diagnostic formatting.

Test [positional arguments](#positional-arguments) with required, optional
and mixed declarations. Check both stopping conditions and verify omitted
arguments are absent. Cover numeric boundaries and overflow, partial
conversions, non-finite floats, exact Boolean and enumeration matches, and
preservation of string values.

Check that registered names follow the naming rules. Cover invalid ordering, case
mismatches, missing values, unsupported syntax and repeated flags or options.
For [option definition validation](#option-definition-validation), compare
the full error vector, including order and indices. Cover group placement,
invalid and conflicting names, mismatched kinds and value definitions,
unsupported collection types and invalid enumeration choices. Check that
scalar enumerations still accept commas and surrounding whitespace.
Verify that reordering flags produces equal results, an omitted flag is absent,
and a supplied Boolean `false` remains distinguishable from an omitted option.
For collections, test duplicates after type conversion as well as after trimming.
The examples below assume a severity enumeration and a scalar output path.

| Example input | Expected result |
| --- | --- |
| `--severity moderate` | One element |
| `--severity " moderate , severe "` | Two elements in the supplied order |
| `--severity moderate --severity severe` | Repeated option error |
| `--severity "moderate, moderate"` | Duplicate element error after trimming |
| `--severity "moderate, ,severe"` | Empty element error |
| `--output-file "Reports, 2026.csv"` | One unchanged scalar string |

### CLI dispatch and formatting tests

Check that every executable command has exactly one handler and that every
registered handler maps to a known command. Groups that only list subcommands
need no execution handler. Use test handlers to verify that dispatch forwards
the parsed values unchanged to the selected handler and that parse errors
invoke no handler. Test help, result formatting and diagnostics separately.

### In-process CLI unit tests

Call the [CLI application](#cli-application-and-entry-point) directly from
GoogleTest with the real parser, dispatcher and formatters. Mock the
application services with GoogleMock. Verify which operation the CLI
requests, the exact arguments and the number of calls. For invalid input
or help requests, verify that the CLI never calls the operation.

For example, a test of the planned `policies show 20 --format json` command
would expect one policy lookup with the integer ID `20`. Have the mock return
policy data in one case and a lookup failure in another. Check how the CLI
formats each result and selects the exit code. An invalid ID should produce
a usage error with zero lookups.

Compare all three fields of `CliResult` exactly, including empty strings and
final newlines. Obtain the expected version from CMake's `PROJECT_VERSION`.

The cases below describe the [planned CLI](#cli-design). Until help is
implemented, missing, unknown or extra arguments produce empty standard output,
`Usage: echoferret version\n` on standard error and exit code 2.

| Arguments after the executable name | `stdout_text` | `stderr_text` | `exit_code` |
| --- | --- | --- | --- |
| `["version"]` | Project version followed by a newline | Empty | 0 |
| `[]` | General help | Empty | 0 |
| `["help"]` | Same general help | Empty | 0 |
| `["help", "version"]` | Help for `version` | Empty | 0 |
| `["help", "unknown"]` | Empty | Unknown command diagnostic | 2 |
| `["unknown"]` | Empty | Unknown command diagnostic | 2 |
| `["version", "extra"]` | Empty | Unexpected argument diagnostic | 2 |

Test that unsupported aliases return 2. When the first command group is added,
verify that invoking it alone matches its explicit help output. Cover valid and
unknown nested help paths without starting the daemon or running the operation.

### Service and integration tests

Give each service its own unit tests for business rules and error handling.
For example, a policy service test can mock the repository to simulate a
storage failure. Give the repository its own unit tests and use integration
tests with an isolated database to verify what it actually reads or writes.

Use end-to-end tests to check that the real components work together on
representative paths. Keep exhaustive combinations of inputs and failures
in the unit and integration suites.

### Manual CLI checks

After changing the entry point, run `make build` and check a successful command
and a usage error in the terminal. For example, `./build/echoferret version`
should print the version on standard output and return 0. Running
`./build/echoferret unknown` should print a diagnostic on standard error and
return 2. Redirect the streams separately to verify where the text goes and
run `echo $?` immediately after each invocation to check the process status.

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

Aim for **100% coverage of maintained application logic** across the combined
unit and integration suites, including in-process CLI unit tests. A call to
a mock gives no coverage of the real service implementation. Manual checks,
end-to-end tests, privileged tests and development script tests do not
contribute to these percentages. Measure each objective independently.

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
- **Review entry points.** An entry point may qualify for exclusion only when
  it forwards arguments, writes the prepared output and returns the selected
  exit code. Keep it in the source inventory and verify those operations
  [manually](#manual-cli-checks). The CLI entry point in
  [`src/cli/main.cpp`](src/cli/main.cpp) delegates validation and exit code
  selection to `run_cli()`, which remains in scope for automated coverage.
- **Account for exclusions.** Exclude third-party code, standard library implementations,
  generated code and test code from application coverage. Each additional exclusion,
  including a qualifying entry point, requires explicit maintainer review, approval
  and a documented reason. Never remove defensive checks, weaken assertions or
  exclude difficult application logic to improve a percentage.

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
- Choose tool versions, formatting rules, remaining C++ identifier conventions,
  lint rules and compiler warning policy. The zero-warning requirement above
  applies to documentation.
- Choose sanitizer configurations.

### Application design

Revisit extraction, distribution and independent versioning of the
[parser](#project-layout) when another application needs it.

After the basic infrastructure is in place, revisit how collection status, policy
evaluation and finding lifecycle relate. One case to work through is an open violation
followed by a check that can no longer inspect the path.

Before implementing the relevant components, agree on policy format and precedence,
the supported account-access model, privilege boundaries, persistent state and the
interaction between the daemon and CLI. Record decisions and their rationale here
as they are made.
