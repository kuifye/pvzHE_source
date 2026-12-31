#!/bin/sh
# Compiles the SAME production transition C unit that native/CMakeLists.txt
# links for PS Vita. Requires only a host C11 compiler; no VitaSDK or assets.
set -eu
cd "$(dirname "$0")/../.."
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
    -I native/src/battle \
    -include tools/host_probe/zombie_special_mock.h \
    native/src/battle/zombie_special_action.c \
    tools/host_probe/probe_zombie_special_action.c \
    -lm -o "$tmpdir/zombie-special-action"
"$tmpdir/zombie-special-action"
