#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -I native/src/animation tools/host_probe/probe_zombie_pose_atomic.c \
  -o "$tmpdir/zombie-pose-atomic"
"$tmpdir/zombie-pose-atomic"
