# Developing Echo Ferret

The [README](README.md) guides the project's design and scope. This guide records the
development decisions made so far and the checks contributors should expect. The project
is still in planning. Build, test and documentation commands will be added here as they
are implemented and verified on Linux.

## Agreed development tools

| Area | Decision | Rationale |
| --- | --- | --- |
| Platform | Native Linux on Debian and Ubuntu | Develop and verify the same application on both distributions. |
| Language | C++20 | Use a common language baseline across both distributions without requiring C++23 features. |
| Build | CMake | Describe the application and test builds together and keep generated files outside the source tree. |
| Automated tests | GoogleTest | Express expected behavior, share test fixtures and identify individual failing cases. |
| Formatting | Clang-Format | Apply a consistent style to C++ source files and headers. |
| Static analysis | Clang-Tidy | Detect likely defects and enforce agreed coding conventions. |
| Source documentation | Doxygen | Check documentation during development and generate a browsable reference. |

C++20 settles the language choice left open in the README's
[technical direction](README.md#technical-direction). The initial architecture target is
x86-64. Minimum supported distribution and tool versions remain open. A development
target becomes a supported platform only after verification.

Keep development tools out of the daemon's runtime requirements. Formatting and lint
checks should leave the working tree unchanged. Run automatic fixes separately so their
effects can be reviewed.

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

| Test type | What to verify |
| --- | --- |
| Unit | Exercise policy and permission logic with controlled inputs, including boundary cases and simulated operating system failures. |
| Integration | Use temporary files, directories and isolated test identities to check actual Linux behavior and interactions between components. |
| End-to-end | Exercise built executables, including CLI output, exit status and daemon startup and shutdown as those interfaces become available. |
| Privileged system | Run cases requiring elevated privileges only in a separate, approved, disposable Linux environment. |

Default tests must run without elevation, real credentials or production services. Never
change production accounts, groups, data or live system configuration. Clean up only
resources created by the test.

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
integration suites. Measure each objective independently.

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
- Settle test execution, mocking, sanitizer configurations and CMake target names.
  CTest and GoogleMock are candidates. Document the verified workflow during setup.

### Application design

After the basic infrastructure is in place, revisit how collection status, policy
evaluation and finding lifecycle relate. One case to work through is an open violation
followed by a check that can no longer inspect the path.

Before implementing the relevant components, agree on policy format and precedence,
the supported account-access model, privilege boundaries, persistent state and the
interaction between the daemon and CLI. Record decisions and their rationale here
as they are made.
