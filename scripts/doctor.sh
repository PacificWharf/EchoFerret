#!/bin/sh
# Run from the project root, even if Make is missing.
set -eu

package_manifest=dependencies/build.txt
command_manifest=dependencies/build-commands.txt
failed=no

quiet=no
# Check the argument count first so && skips "$1" when no argument was given.
if [ "$#" -eq 1 ] && [ "$1" = "--quiet" ]; then
    quiet=yes
    # With no command, exec redirects stdout for the rest of this script.
    # Messages sent to stderr with >&2 still reach the terminal.
    exec >/dev/null
elif [ "$#" -ne 0 ]; then
    echo "Usage: doctor.sh [--quiet]" >&2
    exit 2
fi

# Look up terminal color codes once. If any lookup fails, use plain text.
load_colors() {
    colors=$(tput colors) && [ "$colors" -ge 8 ] &&
        red=$(tput setaf 1) &&
        green=$(tput setaf 2) &&
        yellow=$(tput setaf 3) &&
        white=$(tput setaf 7) &&
        reset=$(tput sgr0)
}

use_color=no
if [ "$quiet" = no ] && [ -z "${NO_COLOR:-}" ] &&
    { [ -t 1 ] || [ -t 2 ]; } && load_colors 2>/dev/null; then
    use_color=yes
fi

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

for manifest in "$package_manifest" "$command_manifest"; do
    if [ ! -f "$manifest" ] || [ ! -r "$manifest" ]; then
        report ERROR "Cannot read $manifest." >&2
        fail_check
    fi
done

echo "Build packages"
# Only the lookup's exit status matters. 2>&1 sends stderr to the same
# destination as stdout, which has already been redirected to /dev/null.
if ! command -v dpkg-query >/dev/null 2>&1; then
    report UNKNOWN "dpkg-query is unavailable. Cannot check installed packages."
    failed=yes
else
    # Single quotes leave the field names intact for dpkg-query to expand.
    format='${db:Status-Status} ${Version}'
    found_package=no
    # Redirect input at "done <" in both loops. Piping into while can run it
    # in a separate shell, losing changes to the failure flag.
    # read -r preserves backslashes. The || test keeps a final line without a newline.
    while read -r package || [ -n "$package" ]; do
        [ -n "$package" ] || continue
        found_package=yes
        # dpkg-query returns 1 for a missing package and 2 for a query error.
        status=0
        # $(...) captures stdout. The assignment after || runs only on failure,
        # while $? still holds the query's exit code.
        info=$(dpkg-query -W -f="$format" -- "$package" 2>/dev/null) || status=$?
        # The braces group a second failure case where the query succeeded
        # but returned no package information (-z tests for an empty string).
        if [ "$status" -gt 1 ] || { [ "$status" -eq 0 ] && [ -z "$info" ]; }; then
            report UNKNOWN "Cannot check $package."
            failed=yes
        elif [ "$status" -eq 0 ] && [ "${info%% *}" = installed ]; then
            # For "installed 12.10ubuntu1", %% strips the longest suffix matching
            # " *" to get "installed". The # strips the shortest prefix matching
            # "* " to get "12.10ubuntu1".
            report OK "$package" "${info#* }"
        else
            report MISSING "$package"
            failed=yes
        fi
    done < "$package_manifest"
    if [ "$found_package" = no ]; then
        report ERROR "$package_manifest lists no packages." >&2
        fail_check
    fi
fi

printf '\nCommands on PATH\n'
found_command=no
while read -r tool || [ -n "$tool" ]; do
    [ -n "$tool" ] || continue
    found_command=yes
    # command -v looks up the tool without running it. The -- ends option parsing.
    if path=$(command -v -- "$tool"); then
        report OK "$tool" "$path"
    else
        report MISSING "$tool"
        failed=yes
    fi
done < "$command_manifest"
if [ "$found_command" = no ]; then
    report ERROR "$command_manifest lists no commands." >&2
    fail_check
fi

if [ "$failed" = yes ]; then
    if [ "$quiet" = yes ]; then
        echo "Build dependency check failed. Run 'make doctor' for details." >&2
    fi
    fail_check
fi

exit 0
