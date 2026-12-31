#!/bin/sh
# Build outside the source tree; retain existing caches and old builds.
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
VITASDK=${VITASDK:-/home/x99/misc/env/vitasdk}
export VITASDK
PATH="$VITASDK/bin:$PATH"
export PATH
BUILD_DIR=${PVZ_BUILD_DIR:-"$PROJECT_ROOT/vpk/build"}
OUTPUT_DIR=${PVZ_OUTPUT_DIR:-"$PROJECT_ROOT/vpk"}
case "$OUTPUT_DIR" in
    /*) ;;
    *) OUTPUT_DIR="$PROJECT_ROOT/$OUTPUT_DIR" ;;
esac
case "$BUILD_DIR" in
    /*) ;;
    *) BUILD_DIR="$PROJECT_ROOT/$BUILD_DIR" ;;
esac

# v338-cache-guard
# vpk/build、native/build 这些老缓存的 CMakeCache.txt 是从另一份源码拷贝
# （/mnt/misc/pvzHE_psv）生成的；在本机源码树里复用它们，cmake 会直接报
#   The source ".../native/CMakeLists.txt" does not match the source
#   ".../native/CMakeLists.txt" used to generate cache
# 并拒绝配置 —— 表现就是「构建怎么都起不来」。缓存与当前源码不一致时只清
# 缓存文件重新配置，build 目录里的其它产物保持不动。
if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    CACHED_SRC=$(sed -n "s/^CMAKE_HOME_DIRECTORY:INTERNAL=//p" "$BUILD_DIR/CMakeCache.txt" | head -1)
    if [ -n "$CACHED_SRC" ] && [ "$CACHED_SRC" != "$SCRIPT_DIR" ]; then
        printf "检测到 %s 的 cmake 缓存来自 %s（当前源码 %s），清理缓存后重新配置。\n" \
            "$BUILD_DIR" "$CACHED_SRC" "$SCRIPT_DIR"
        rm -f "$BUILD_DIR/CMakeCache.txt"
        rm -rf "$BUILD_DIR/CMakeFiles"
    fi
fi
# v159 宝石迷阵贴图：native/ 整目录被 .gitignore 忽略，换机拉仓库后
# native/assets/game/bgh/ 会是空的；CMake 的 file(GLOB) 在那个情况下
# 只会得到空列表，VPK 照样生成、实机却全员回退成缺素材占位。
# 因此出包前先确认 16 张都在，缺了就用已有工具链重导一次
# （前 10 张来自 pck，后 6 张来自原版 PVZ 逆向仓库 Resources/images；
#  工具链见 tools/export_bgh_assets.py；正常出包不产生额外 IO）。
BGH_DIR="$PROJECT_ROOT/native/assets/game/bgh"
BGH_NEED="bg_wood.png btn_brown.png btn_brown_down.png btn_purple.png \
btn_purple_small.png price_tag.png panel_paper.png thumb_swap.png \
thumb_twist.png flash.png shop_upgrade.png shop_crater.png \
shop_shuffle.png shop_tallnut.png crater.png twist_overlay.png"
BGH_MISSING=0
for f in $BGH_NEED; do
    [ -s "$BGH_DIR/$f" ] || BGH_MISSING=1
done
if [ "$BGH_MISSING" -ne 0 ]; then
    printf '宝石迷阵 pck 贴图缺失，调用 export_bgh_assets.py 重导 ...\n'
    PYTHONPATH="$PROJECT_ROOT/tools${PYTHONPATH:+:$PYTHONPATH}" \
    python3 "$PROJECT_ROOT/tools/export_bgh_assets.py" || {
        printf 'ERROR: 宝石迷阵 pck 素材导出失败，拒绝打包。\n' >&2
        exit 1
    }
fi
# v195「我是僵尸」原作美术：同上，native/assets/ 不入库，换机后
# assets/game/izm/{Brain,SunBrain,Stripe}.png 与 mode_ui/izm_atlas.png 会丢；
# CMakeLists 用 file(GLOB)，缺图时 VPK 照样生成、实机却全是空位。
# 出包前确认 4 张都在，缺了就从 pck 重导一次（正常出包不产生额外 IO）。
IZM_DIR="$PROJECT_ROOT/native/assets/game/izm"
IZM_MODE_UI_DIR="$PROJECT_ROOT/native/assets/game/mode_ui"
IZM_MISSING=0
for f in Brain.png SunBrain.png Stripe.png; do
    [ -s "$IZM_DIR/$f" ] || IZM_MISSING=1
done
[ -s "$IZM_MODE_UI_DIR/izm_atlas.png" ] || IZM_MISSING=1
if [ "$IZM_MISSING" -ne 0 ]; then
    printf '我是僵尸 pck 素材缺失，调用 export_izm_art.py 重导 ...\n'
    PYTHONPATH="$PROJECT_ROOT/tools${PYTHONPATH:+:$PYTHONPATH}" \
    python3 "$PROJECT_ROOT/tools/export_izm_art.py" || {
        printf 'ERROR: 我是僵尸 pck 素材导出失败，拒绝打包。\n' >&2
        exit 1
    }
fi
# 角色脚底阴影（pck Asset/Texture/Character/Effect/Shadow.png）。
# 和上面 bgh/ 同理：native/assets/ 不入库，换机后这张图会丢；
# CMakeLists 里是显式 FILE，虽然打包会直接报错而不是静默漏图，
# 但自动重导一次能省掉一次失败的构建。
CHAR_SHADOW="$PROJECT_ROOT/native/assets/game/char_shadow.png"
if [ ! -s "$CHAR_SHADOW" ]; then
    printf '角色脚底阴影缺失，调用 export_char_shadow.py 重导 ...\n'
    PYTHONPATH="$PROJECT_ROOT/tools${PYTHONPATH:+:$PYTHONPATH}" \
    python3 "$PROJECT_ROOT/tools/export_char_shadow.py" || {
        printf 'ERROR: 角色阴影 pck 素材导出失败，拒绝打包。\n' >&2
        exit 1
    }
fi
# v190 亡语坑洞图集 + 死灵法师施法条带（同一个脚本从 pck 的 Crater 角色与
# ZombieNecromancer 的 Spawn 剪辑导出）。两张都缺一不可：缺图集则坑洞全空，
# 缺 Spawn 条带则死灵法师召唤时整只僵尸绘制失败（zombie_sprite 返回空条）。
CRATER_ART="$PROJECT_ROOT/native/assets/game/zombie_craters.png"
NECRO_SPAWN="$PROJECT_ROOT/native/assets/game/zombies/ZombieNecromancer/ZombieNecromancer_Spawn.png"
if [ ! -s "$CRATER_ART" ] || [ ! -s "$NECRO_SPAWN" ]; then
    printf '亡语坑洞图集/死灵法师施法条带缺失，调用 export_zombie_crater_art.py 重导 ...\n'
    PYTHONPATH="$PROJECT_ROOT/tools${PYTHONPATH:+:$PYTHONPATH}" \
    python3 "$PROJECT_ROOT/tools/export_zombie_crater_art.py" || {
        printf 'ERROR: 坑洞/施法 pck 素材导出失败，拒绝打包。\n' >&2
        exit 1
    }
fi
# v230 玩家面板整图底图：源图在 assets-src/menu/（入库），native/ 被忽略。
# 换机拉仓库或用 --no-sync 的 PC 构建，native/assets/game/menu/ 里会没有它，
# 而 CMakeLists 是显式 FILE，缺文件会直接配不过；所以出包前补拷一次。
# 只在目标缺失或源更新时写，正常构建不产生额外 IO。
PROFILE_FULL_SRC="$PROJECT_ROOT/assets-src/menu/profile_dialog_full.png"
PROFILE_FULL_DST="$SCRIPT_DIR/assets/game/menu/profile_dialog_full.png"
if [ ! -s "$PROFILE_FULL_SRC" ]; then
    printf 'ERROR: 玩家面板整图底图缺失：%s\n' "$PROFILE_FULL_SRC" >&2
    exit 1
fi
if [ ! -s "$PROFILE_FULL_DST" ] || [ "$PROFILE_FULL_SRC" -nt "$PROFILE_FULL_DST" ]; then
    mkdir -p "$SCRIPT_DIR/assets/game/menu"
    cp "$PROFILE_FULL_SRC" "$PROFILE_FULL_DST" || {
        printf 'ERROR: 玩家面板整图底图拷贝失败。\n' >&2
        exit 1
    }
fi
# v365（用户 2026-12-05）：默认出最精简 VPK —— 数据包不内嵌，只留 eboot/sce_sys
# 和 pick 两张小图（约 2.9 MiB）。BossHD / giant_death_p8 等大件都在外置数据包里。
# 需要内嵌时：PVZ_VPK_SLIM=OFF sh native/build.sh
# v392 日志总开关：调试期默认开（boot.log 照常）。发布给玩家的构建加
#   PVZ_RELEASE=1 sh native/build.sh
# 即以 -DPVZ_LOG_ENABLE=0 -DPVZ_NO_DIAGNOSTIC_FILES 编译：boot.log 不再打开、
# gallery/audio 旁路诊断文件一并关闭；实机放一个 ux0:data/PVZH/debug_log.txt
# 可临时恢复 boot.log 取证（逃生门在 main.c）。
if [ "${PVZ_RELEASE:-0}" = "1" ]; then
    PVZ_LOG_CFLAGS="-DPVZ_LOG_ENABLE=0 -DPVZ_NO_DIAGNOSTIC_FILES"
else
    PVZ_LOG_CFLAGS=""
fi
cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS="$PVZ_LOG_CFLAGS" \
    -DPVZ_VPK_SLIM="${PVZ_VPK_SLIM:-ON}"
cmake --build "$BUILD_DIR" -j "${PVZ_BUILD_JOBS:-8}"
mkdir -p "$OUTPUT_DIR"
# 植物动画（已分页的 4 帧一页 PNG）是数据包的必要组成，但 package_data.py 的
# --plants-dir 现已默认指向正式源，下面仍显式传入以支持 PVZ_PLANTS_DIR。
# 2026-11-05 曾因此静默丢过 634 张植物分页（数据包照样生成、不报错，进游戏只是
# 植物动画全没了）；后来又因为源指向 work/ 下的临时暂存目录（只有 15 页攻击动画），
# 37 条攻击动画目录全部找不到贴图，表现为「所有植物都不攻击」。
# 现在正式源固定在 native/assets/game/plants_anim，由 tools/gen_plants_anim.py 生成，
# 来源清单见 plants_anim_provenance.json；打包前先做目录表↔贴图一致性校验。
PLANTS_DIR=${PVZ_PLANTS_DIR:-"$PROJECT_ROOT/native/assets/game/plants_anim"}
if [ ! -d "$PLANTS_DIR" ]; then
    printf 'ERROR: 植物动画源缺失：%s\n' "$PLANTS_DIR" >&2
    printf '       请先运行 tools/gen_plants_anim.py 生成，或用 PVZ_PLANTS_DIR 指定目录。\n' >&2
    exit 1
fi
python3 "$PROJECT_ROOT/tools/check_plants_anim.py" --plants-dir "$PLANTS_DIR" || {
    printf 'ERROR: 植物动画目录表与贴图不一致，拒绝打包（见上方缺项）。\n' >&2
    exit 1
}
# 僵尸侧对称校验：v76/v77 手工合并的 67 个变体目录、手写补充表与合并索引
# 无法由主烘焙重建。全量重烘焙若把它们冲掉，打包仍会成功、实机却大面积缺外观。
# 该检查同时堵住 catalog 引用缺源图的静默缺页（见 PVZ-PSV-02 §3.3）。
PYTHONPATH="$PROJECT_ROOT/tools${PYTHONPATH:+:$PYTHONPATH}" \
python3 -m pvztool.animation.zombie_handmade check || {
    printf 'ERROR: 僵尸手工素材层不完整或索引契约被破坏，拒绝打包。\n' >&2
    printf '       回放方式见 handle_bake/zombie_handmade/README.md 第 4 节。\n' >&2
    exit 1
}
python3 "$SCRIPT_DIR/package_data.py" --output-dir "$OUTPUT_DIR" --plants-dir "$PLANTS_DIR" --app-assets-manifest "$BUILD_DIR/external_assets.tsv"
cp "$BUILD_DIR/pvzhyb.vpk" "$OUTPUT_DIR/pvzhyb.vpk.tmp"
mv "$OUTPUT_DIR/pvzhyb.vpk.tmp" "$OUTPUT_DIR/pvzhyb.vpk"
printf '\nBuild outputs: %s\n' "$BUILD_DIR"
ls -l "$OUTPUT_DIR/pvzhyb.vpk" "$OUTPUT_DIR/PVZH/DATA_PACK_VERSION.txt"
