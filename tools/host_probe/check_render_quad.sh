#!/bin/sh
# Portable, VitaSDK-free contract check for the immediate sprite submission path.
# Uses the repository's real sprite_quad.c and sprite_draw_stats.h together with
# a minimal Vita2D mock. It does NOT validate the PS Vita SDK or hardware.
set -eu
cd "$(dirname "$0")/../.."
test -f native/src/rendering/sprite_quad.c
test -f native/src/animation/sprite_draw_stats.h
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -DPVZ_PERF_STATS=0 \
    -I tools/host_probe/render_quad_mock \
    -I native/src/rendering \
    -I native/src/animation \
    tools/host_probe/sprite_quad_probe.c \
    native/src/rendering/sprite_quad.c \
    -lm -o "$tmpdir/render-quad-probe"
"$tmpdir/render-quad-probe"

# T11 opt-in path: compile the same production .c under a separate mock
# recorder. It must preserve submission order and fall back without batching.
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic -DPVZ_PERF_STATS=0 \
    -I tools/host_probe/render_quad_mock \
    -I native/src/rendering \
    -I native/src/animation \
    tools/host_probe/sprite_quad_batch_probe.c \
    native/src/rendering/sprite_quad.c \
    -lm -o "$tmpdir/render-quad-batch-probe"
"$tmpdir/render-quad-batch-probe"
printf '%s\n' 'render quad host contract PASS'
