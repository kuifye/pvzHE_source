#!/bin/sh
# 在 PC 上编译并运行 BGM 播放状态机仿真（不需要 vitasdk）
set -e
cd "$(dirname "$0")"
SRC=../../native/src
mkdir -p build
gcc -O1 -w -Istub -I"$SRC/audio" \
    audio_sim.c "$SRC/audio/audio_bgm.c" -o build/audio_sim
echo "built: $(pwd)/build/audio_sim"
