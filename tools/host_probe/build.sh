#!/bin/sh
# 在 PC 上编译行为探针（不需要 vitasdk）
set -e
cd "$(dirname "$0")"
SRC=../../native/src
mkdir -p build
gcc -O0 -w -Istub -I"$SRC" -I"$SRC/gameplay" -I"$SRC/battle" -I"$SRC/orig" \
    probe.c "$SRC/gameplay/plant_behavior.c" -o build/probe
echo "built: $(pwd)/build/probe"
