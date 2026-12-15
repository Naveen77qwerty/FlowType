#!/usr/bin/env bash
# Build FlowType and run its checks, the way the CI workflow does, without taking the whole machine.
#
#   scripts/check.sh              build, then run every check
#   scripts/check.sh --quick      skip course_walk_tests, which alone takes about two minutes
#   scripts/check.sh --bare       run with no fonts installed, which is what the CI machines look like
#   scripts/check.sh --quick --bare
#
# --bare is the one worth knowing: the CI machines have no fonts, and checks that compare pictures of text pass here
# and fail there. This reproduces that in seconds instead of a ten-minute round trip through CI.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="$root/build"
jobs="${FLOWTYPE_BUILD_JOBS:-3}"
quick=""
bare=""
for argument in "$@"; do
    case "$argument" in
        --quick) quick=1 ;;
        --bare)  bare=1 ;;
        *) echo "unknown option: $argument" >&2; exit 2 ;;
    esac
done

[ -f "$build/CMakeCache.txt" ] || cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Debug
nice -n 19 cmake --build "$build" -j"$jobs"

export QT_QPA_PLATFORM=offscreen
if [ -n "$bare" ]; then
    empty="$(mktemp -d)"
    printf '<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd"><fontconfig><dir>%s</dir><cachedir>%s</cachedir></fontconfig>\n' \
        "$empty" "$empty" > "$empty/fonts.conf"
    export FONTCONFIG_FILE="$empty/fonts.conf"
    echo "running with no fonts, as the CI machines have none"
fi

cd "$build"
if [ -n "$quick" ]; then
    nice -n 19 ctest -j"$jobs" --output-on-failure -E course_walk
else
    nice -n 19 ctest -j"$jobs" --output-on-failure
fi
