#!/bin/sh
# Run from the project root. Only the development script uses these fixtures.
set -eu

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/bin" "$work/dependencies" "$work/scripts"
cp GNUmakefile "$work/"
cp scripts/doctor.sh "$work/scripts/"
printf 'example-dev\n' > "$work/dependencies/test.txt"
printf 'ctest\n' > "$work/dependencies/test-commands.txt"
ln -s /bin/true "$work/bin/ctest"

cat > "$work/bin/dpkg-query" <<'EOF'
#!/bin/sh
[ -f installed ] || exit 1
echo 'installed 1.0'
EOF

cat > "$work/bin/sudo" <<'EOF'
#!/bin/sh
printf '%s\n' "$@" >> requested
: > installed
EOF
chmod +x "$work/bin/dpkg-query" "$work/bin/sudo"

# Only the fixtures are on PATH. The sudo stand-in records arguments and
# changes the next query result without ever executing the requested command.
run_doctor() {
    status=0
    (
        cd "$work" || exit 1
        PATH="$PWD/bin" /usr/bin/make doctor "$@" -- --test
    ) > "$work/report" 2>&1 || status=$?
}

run_doctor < /dev/null
test "$status" -eq 2
test ! -f "$work/requested"
grep -Fxq 'Test packages' "$work/report"
grep -Fxq 'Test commands on PATH' "$work/report"
grep -Fq '[MISSING] example-dev' "$work/report"
grep -Fq "Run 'make doctor fix' to install missing packages." "$work/report"

run_doctor fix < /dev/null
test "$status" -eq 2
test ! -f "$work/requested"
grep -Fq 'Installation cancelled.' "$work/report"

printf '\n' > "$work/enter"
run_doctor fix < "$work/enter"
test "$status" -eq 2
test ! -f "$work/requested"
grep -Fq 'Installation cancelled.' "$work/report"

run_doctor fix <<'EOF'
y
EOF
test "$status" -eq 0
printf '%s\n' apt install --no-remove --no-upgrade example-dev | diff -u - "$work/requested"
grep -Fq '[OK]      example-dev (1.0)' "$work/report"
echo "Doctor fix checks passed."
