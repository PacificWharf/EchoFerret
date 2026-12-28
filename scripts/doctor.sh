#!/bin/sh
# Run from the project root, even if Make is missing.
set -eu

fix=no
quiet=no
check_build=no
check_test=no

# "$@" preserves each argument as a separate word, even if it contains spaces.
for option in "$@"; do
    case "$option" in
        --build) check_build=yes ;;
        --test)  check_test=yes ;;
        --fix)   fix=yes ;;
        --quiet) quiet=yes ;;
        *)
            echo "Usage: doctor.sh [--build] [--test] [--quiet | --fix]" >&2
            exit 2
            ;;
    esac
done

# With no group selected, check everything. --quiet only changes the output.
if [ "$check_build" = no ] && [ "$check_test" = no ]; then
    check_build=yes
    check_test=yes
fi

if [ "$quiet" = yes ]; then
    if [ "$fix" = yes ]; then
        echo "Cannot combine --fix and --quiet." >&2
        exit 2
    fi
    # With no command, exec redirects stdout for the rest of this script.
    # Messages sent to stderr with >&2 still reach the terminal.
    exec >/dev/null
fi

# Look up terminal color codes once. If any lookup fails, use plain text.
load_colors() {
    colors=$(tput colors) && [ "$colors" -ge 8 ] &&
        red=$(tput setaf 1) &&
        green=$(tput setaf 2) &&
        yellow=$(tput setaf 3) &&
        cyan=$(tput setaf 6) &&
        white=$(tput setaf 7) &&
        reset=$(tput sgr0)
}

# -t tests whether a stream is a terminal. Either stdout (1) or stderr (2)
# may need color, so report checks the actual destination of each message.
use_color=no
if [ "$quiet" = no ] && [ -z "${NO_COLOR:-}" ] &&
    { [ -t 1 ] || [ -t 2 ]; } && load_colors 2>/dev/null; then
    use_color=yes
    bold=$(tput bold 2>/dev/null) || bold=
fi

heading() {
    if [ "$use_color" = yes ] && [ -t 1 ]; then
        printf '%s%s%s\n' "$bold$cyan" "$1" "$reset"
    else
        echo "$1"
    fi
}

report() {
    color=
    detail_color=
    end_color=
    # Check the destination here because some callers redirect reports to stderr.
    if [ "$use_color" = yes ] && [ -t 1 ]; then
        case "$1" in
            OK)            color=$green ;;
            UNKNOWN)       color=$yellow ;;
            MISSING|ERROR) color=$red ;;
        esac
        detail_color=$white
        end_color=$reset
    fi

    # Keep color codes outside %-9s so they don't affect column alignment.
    printf '%s%-9s%s %s' "$color" "[$1]" "$end_color" "$2"
    # The optional third argument is a package version or command path.
    if [ "$#" -eq 3 ]; then
        printf ' %s(%s)%s' "$detail_color" "$3" "$end_color"
    fi
    printf '\n'
}

fail_check() {
    # Make increments MAKELEVEL for recipes. The :-0 fallback treats an unset
    # or empty value as zero, so only Make gets a blank line before its error.
    if [ "${MAKELEVEL:-0}" -gt 0 ]; then
        printf '\n' >&2
    fi
    exit 2
}

# An incomplete report blocks installation even if other packages are missing.
readable_manifest() {
    if [ ! -f "$1" ] || [ ! -r "$1" ]; then
        report ERROR "Cannot read $1." >&2
        incomplete=yes
        return 1
    fi
}

check_packages() {
    package_manifest=$1
    # Both check functions use "|| return 0" so set -e lets the script
    # continue with the next manifest after a reported error.
    readable_manifest "$package_manifest" || return 0

    # Discard both streams. Only the lookup's exit status matters.
    if ! command -v dpkg-query >/dev/null 2>&1; then
        report UNKNOWN "dpkg-query is unavailable. Cannot check installed packages."
        incomplete=yes
        # A bare return inherits the successful status of the assignment above.
        return
    fi

    # Single quotes leave the field names intact for dpkg-query to expand.
    format='${db:Status-Status} ${Version}'
    found_package=no
    # Redirect input at "done <" in both loops. Piping into while can run it
    # in a separate shell, losing the list of missing packages.
    # read -r preserves backslashes. The || test keeps a final line without a newline.
    while read -r package || [ -n "$package" ]; do
        [ -n "$package" ] || continue
        found_package=yes
        # Accept plain Debian package names only. A trailing dash tells APT
        # to remove a package, even in an install command.
        case "$package" in
            ?|[!a-z0-9]*|*[!a-z0-9+.-]*|*-)
                report ERROR "Invalid package name in $package_manifest." >&2
                incomplete=yes
                continue
                ;;
        esac
        # dpkg-query returns 1 for a missing package and 2 for a query error.
        status=0
        # $(...) captures stdout. The assignment after || runs only on failure,
        # while $? still holds the query's exit code.
        info=$(dpkg-query -W -f="$format" -- "$package" 2>/dev/null) || status=$?
        # Match the exit code and the first word of "status version" together.
        # Only a missing record or an explicitly absent package is safe to add.
        case "$status:${info%% *}" in
            0:installed)
                # Strip the prefix through the first space to get the version.
                report OK "$package" "${info#* }"
                ;;
            1:|0:config-files|0:not-installed)
                report MISSING "$package"
                # Two dependency groups may require the same package.
                case " $missing_packages " in
                    *" $package "*) ;;
                    *) missing_packages="$missing_packages $package" ;;
                esac
                ;;
            *)
                report UNKNOWN "Cannot confirm the installation state of $package."
                incomplete=yes
                ;;
        esac
    done < "$package_manifest"
    if [ "$found_package" = no ]; then
        report ERROR "$package_manifest lists no packages." >&2
        incomplete=yes
    fi
}

check_commands() {
    command_manifest=$1
    readable_manifest "$command_manifest" || return 0

    found_command=no
    while read -r tool || [ -n "$tool" ]; do
        [ -n "$tool" ] || continue
        found_command=yes
        # command -v looks up the tool without running it. The -- ends option parsing.
        if path=$(command -v -- "$tool"); then
            report OK "$tool" "$path"
        else
            report MISSING "$tool"
            missing_command=yes
        fi
    done < "$command_manifest"
    if [ "$found_command" = no ]; then
        report ERROR "$command_manifest lists no commands." >&2
        incomplete=yes
    fi
}

check_dependencies() {
    incomplete=no
    missing_packages=
    missing_command=no

    # Keep packages together and commands together regardless of flag order.
    if [ "$check_build" = yes ]; then
        heading "Build packages"
        check_packages dependencies/build.txt
    fi
    if [ "$check_test" = yes ]; then
        heading "Test packages"
        check_packages dependencies/test.txt
    fi

    printf '\n'
    if [ "$check_build" = yes ]; then
        heading "Build commands on PATH"
        check_commands dependencies/build-commands.txt
    fi
    if [ "$check_test" = yes ]; then
        heading "Test commands on PATH"
        check_commands dependencies/test-commands.txt
    fi
}

install_missing_packages() {
    # Split only the validated, space-separated package names. Preview and
    # execute the same argument list without interpreting it as shell code.
    set -- sudo apt install --no-remove --no-upgrade $missing_packages
    printf '\nProposed command\n  %s\n\n' "$*" >&2
    printf 'Proceed with installation? [y/N] ' >&2
    if ! IFS= read -r answer; then
        answer=
    fi
    case "$answer" in
        y|Y|[Yy][Ee][Ss]) ;;
        *)
            echo "Installation cancelled." >&2
            fail_check
            ;;
    esac

    if ! "$@"; then
        echo "Package installation failed." >&2
        fail_check
    fi
}

check_dependencies

if [ "$fix" = yes ]; then
    if [ "$incomplete" = yes ]; then
        echo "Checks incomplete. Skipping installation." >&2
        fail_check
    fi
    if [ -n "$missing_packages" ]; then
        install_missing_packages
        printf '\nRechecking dependencies\n\n'
        check_dependencies
    fi
    if [ "$missing_command" = yes ]; then
        echo "Check the missing commands on PATH. Only package manifests are used for installation." >&2
    fi
elif [ "$incomplete" = no ] && [ -n "$missing_packages" ]; then
    printf "\nRun 'make doctor fix' to install missing packages.\n"
fi

if [ "$incomplete" = yes ] || [ -n "$missing_packages" ] || [ "$missing_command" = yes ]; then
    if [ "$quiet" = yes ]; then
        echo "Dependency check failed. Run 'make doctor' for details." >&2
    fi
    fail_check
fi

if [ "$fix" = yes ]; then
    printf '\nAll selected dependencies are satisfied.\n'
fi
exit 0
