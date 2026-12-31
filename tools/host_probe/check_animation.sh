#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined,address \
  -I../../native/src/animation animation_clip_probe.c ../../native/src/animation/animation_clip.c \
  -lm -o build/animation_clip_probe
./build/animation_clip_probe
