cmake_minimum_required(VERSION 3.10)
project(pvzhyb C)
# Keep the reviewed application icon in source control; native/assets is generated.
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../assets-src/app/icon0.png"
               "${CMAKE_CURRENT_SOURCE_DIR}/assets/sce_sys/icon0.png" COPYONLY)

set(CMAKE_C_STANDARD 11)

# ---- Vita 打包参数 ----
set(VITA_APP_NAME "PvZ Hybrid")
set(VITA_TITLEID   "PVZHYB010")
set(VITA_VERSION   "01.01")

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -ffunction-sections -fdata-sections -Wall")
# v43 起 .rodata 增长导致 vita-elf-create 报「segment 1 overlaps」：
# 给 segment0(text/rodata) 与 segment1(data/bss) 之间预留 64KB SCE 元数据 headroom
# （linker script armvita.x 已支持 __sce_headroom 符号，未定义则默认为 0）。
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections -Wl,--defsym=__sce_headroom=0x10000")

add_executable(pvzhyb
    src/main.c
    src/app.c
    src/profile.c
    src/almanac_progress.c
    src/audio/audio.c
    src/audio/audio_bgm.c
    src/audio/audio_sfx.c
    src/platform/input.c
    src/rendering/render.c
    src/rendering/sprite_quad.c
    src/rendering/asset_path.c
    src/rendering/ui_shell_cache.c
    src/rendering/asset_diagnostics.c
    src/rendering/indexed_png.c
    src/rendering/png_cpu_decode.c
    src/rendering/png_decode_worker.c
    src/rendering/texture_memory.c
    src/rendering/gpu_arena.c
    src/rendering/shared_texture.c
    src/rendering/additive_blend.c
    src/rendering/sprite_desaturate.c
    src/rendering/sprite_hue.c
    src/rendering/coin_hud.c
    src/rendering/coin_art.c
    src/rendering/ui.c
    src/rendering/plant_card.c
    src/rendering/grave_art.c
    src/rendering/rise_dirt.c
    src/animation/zombie_head_art.c
    src/scenes/scene_menu.c
    src/scenes/scene_boot.c
    src/scenes/scene_almanac.c
    src/scenes/scene_profiles.c
    src/scenes/scene_shop.c
    src/scenes/scene_select.c
    src/scenes/scene_award.c
    src/scenes/award_video.c
    src/scenes/scene_modes.c
    src/scenes/mode_ui.c
    src/scenes/scene_pick.c
    src/scenes/scene_gallery.c
    src/battle/battle_perf.c
    src/achievements.c
    src/battle/battle_achievements.c
    src/scenes/scene_achievements.c
    src/scenes/scene_settings.c
    src/audio/audio_settings.c
    src/scenes/scene_zen.c
    src/scenes/scene_beghouled.c
    src/zen/zen_model.c
    src/battle/battle.c
    src/battle/victory_sequence.c
    src/battle/battle_map.c
    src/battle/battle_common.c
    src/battle/battle_render.c
    src/battle/battle_render_assets.c
    src/battle/battle_render_background.c
    src/battle/battle_render_night.c
    src/battle/zombie_visual_decision.c
    src/battle/zombie_special_action.c
    src/battle/battle_tutorial.c
    src/battle/battle_render_order.c
    src/battle/battle_wave.c
    src/battle/battle_checkpoint.c
    src/battle/battle_entry_preview.c
    src/battle/battle_world.c
    src/battle/battle_armor_effects.c
    src/battle/battle_fog.c
    src/battle/battle_plants.c
    src/battle/battle_plant_mote_pool.c
    src/battle/battle_plant_mote_target.c
    src/battle/battle_plant_mote_behavior.c
    src/battle/battle_plant_spring.c
    src/battle/battle_plant_lantern.c
    src/battle/battle_plant_kelp.c
    src/battle/battle_plant_hypnopatch.c
    src/battle/battle_plant_auras.c
    src/battle/battle_plant_blower.c
    src/battle/battle_plant_effect_rng.c
    src/battle/battle_plant_death_events.c
    src/battle/battle_plant_summon.c
    src/battle/battle_plant_grave.c
    src/battle/battle_plant_magnet.c
    src/battle/battle_plant_replacement.c
    src/battle/battle_highland_cold.c
    src/battle/battle_plant_life.c
    src/battle/battle_zombies.c
    src/battle/battle_zombie_boss.c
    src/battle/battle_zombie_vehicle.c
    src/battle/battle_zombie_special.c
    src/battle/battle_zombie_ability.c
    src/battle/battle_zombie_hypno_reaction.c
    src/battle/battle_zombie_vehicle_fire.c
    src/battle/battle_zombie_fire_projectile.c
    src/battle/battle_zombie_fire.c
    src/battle/battle_zombie_melee_target.c
    src/battle/battle_zombie_row_index.c
    src/battle/battle_zombie_melee_attack.c
    src/battle/battle_zombie_contact_special.c
    src/battle/battle_zombie_dancer.c
    src/battle/battle_zombie_pole.c
    src/battle/battle_zombie_aquatic.c
    src/battle/battle_zombie_bungee.c
    src/battle/battle_actions.c
    src/battle/battle_vase.c
    src/battle/battle_loot.c
    src/battle/battle_hammer.c
    src/battle/battle_izm.c
    src/battle/battle_input.c
    src/battle/battle_damage.c
    src/battle/battle_gloom.c
    # v310 富有木宝箱（battle.c 已在调 update/on_hit，源文件漏登记会链接失败）
    src/battle/battle_richwood.c
    src/battle/battle_projectiles.c
    src/battle/battle_projectile_change.c
    src/battle/battle_projectile_policy.c
    src/battle/battle_collision.c
    src/battle/battle_entities.c
    src/gameplay/plant_behavior.c
    src/gameplay/beghouled.c
    src/gameplay/plant_sources.c
    src/gameplay/rain_rules.c
    src/gameplay/conveyor_rules.c
    src/gameplay/challenge_wave.c
    src/gameplay/wave_events.c
    src/gameplay/shop_rules.c
    src/gameplay/lookstar_rules.c
    src/gameplay/loot_table.c
    src/animation/animation_clip.c
    src/animation/png_sprite_cache.c
    src/animation/decoded_page_cache.c
    src/animation/sprite_pack.c
    src/animation/sprite_atlas.c
    src/animation/sprite_draw_stats.c
    src/animation/plant_sprite.c
    src/animation/plant_visual_action.c
    src/animation/animation_data_path.c
    src/animation/texture_retire.c
    src/animation/zombie_visual_profile.c
    src/animation/dave_sprite.c
    src/animation/zombie_sprite.c
    src/debug/debug_cheat.c
)

option(PVZ_WRITE_DIAGNOSTIC_FILES "Write boot, audio and benchmark logs on PSV" ON)
if(NOT PVZ_WRITE_DIAGNOSTIC_FILES)
    target_compile_definitions(pvzhyb PRIVATE PVZ_NO_DIAGNOSTIC_FILES=1)
endif()
option(PVZ_ASSET_LOAD_DIAGNOSTICS "Debug-only staged asset loading diagnostics" OFF)
if(PVZ_ASSET_LOAD_DIAGNOSTICS AND PVZ_WRITE_DIAGNOSTIC_FILES)
    target_compile_definitions(pvzhyb PRIVATE PVZ_ASSET_LOAD_DIAGNOSTICS=1)

endif()
option(PVZ_PERF_STATS "Enable low-overhead PSV performance summaries" ON)
if(PVZ_PERF_STATS)
    target_compile_definitions(pvzhyb PRIVATE PVZ_PERF_STATS=1)
else()
    target_compile_definitions(pvzhyb PRIVATE PVZ_PERF_STATS=0)
endif()
target_compile_definitions(pvzhyb PRIVATE PVZ_VITA_BUILD=1)
set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=sceGxmShaderPatcherCreateFragmentProgram -Wl,--wrap=vita2d_wait_rendering_done -Wl,--wrap=vita2d_free_texture -Wl,--wrap=vita2d_free_font")
if(PVZ_PERF_STATS)
    set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=sceGxmDraw -Wl,--wrap=sceGxmSetFragmentTexture -Wl,--wrap=vita2d_pool_memalign -Wl,--wrap=vita2d_draw_array_textured -Wl,--wrap=vita2d_draw_texture_tint_part_scale")
endif()

target_include_directories(pvzhyb PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/generated/animate
    ${CMAKE_CURRENT_SOURCE_DIR}/src/battle
    ${CMAKE_CURRENT_SOURCE_DIR}/src/animation
    ${CMAKE_CURRENT_SOURCE_DIR}/src/scenes
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gameplay
    ${CMAKE_CURRENT_SOURCE_DIR}/src/debug
    ${CMAKE_CURRENT_SOURCE_DIR}/src/zen
    ${CMAKE_CURRENT_SOURCE_DIR}/src/audio
)

target_link_libraries(pvzhyb
    vita2d
    freetype
    bz2
    png
    z
    SceGxm_stub
    SceDisplay_stub
    SceCtrl_stub
    SceAppMgr_stub
    SceCommonDialog_stub
    SceIme_stub
    SceIofilemgr_stub
    SceKernelThreadMgr_stub
    SceSysmodule_stub
    ScePower_stub
    SceTouch_stub
    SceMotion_stub
    SceAudio_stub
    SceAudiodec_stub
    SceAvPlayer_stub
    m
)

vita_create_self(eboot.bin pvzhyb UNSAFE)

# 此版 vita.cmake 的 vita_create_vpk 不支持 DIRECTORY 关键字，
# 故用 glob 把烘焙好的僵尸精灵条（每个 PNG）逐个作为 FILE 注入 vpk，
# 目标路径保持 assets/game/zombies/<Folder>/<PNG>（运行时按 app0:assets/game/zombies/... 读取）。
# v88：原作 BGM OGG —— 已废弃（OGG 软解线 bgm.c/stb_vorbis 于 2026-11-06 移除，
# BGM 走 audio_bgm.c 的 MP3 硬解线，素材在 assets/game/audio/bgm/）。
set(ZOMBIE_ARGS "")
# v87：各僵尸原作头碎片。vita.cmake 不支持 DIRECTORY，按 glob 逐 FILE 注入。
set(ZOMBIE_HEAD_ARGS "")
file(GLOB ZOMBIE_HEAD_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/../assets-src/zombie_heads/*.png")
foreach(p ${ZOMBIE_HEAD_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND ZOMBIE_HEAD_ARGS FILE ../assets-src/zombie_heads/${fn} assets/game/zombie_heads/${fn})
endforeach()
# 大型僵尸资源由 build.sh 生成独立数据包，安装到 ux0:data/PVZH。

file(GLOB MODE_UI_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/mode_ui/*.png")
set(MODE_UI_ARGS "")
foreach(p ${MODE_UI_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND MODE_UI_ARGS FILE assets/game/mode_ui/${fn} assets/game/mode_ui/${fn})
endforeach()

# v200：原作通关「实验记录纸条」（每章第 9 关一张，共 10 张 + 背景 + 小图）。
# 同一份 PNG 既进 ux0 数据包（package_data.py 的 effects/ 组用 rglob 递归收集），
# 也打进主 VPK 的 app0；运行时 animation_data_path() 先查 ux0 再回退 app0，
# 只覆盖数据包或只装主 VPK 都能显示。它们不是帧条，不需要 catalog 拆页。
file(GLOB STORY_NOTE_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/effects/notes/*.png")
set(STORY_NOTE_ARGS "")
foreach(p ${STORY_NOTE_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND STORY_NOTE_ARGS FILE assets/game/effects/notes/${fn} assets/game/effects/notes/${fn})
endforeach()

# SpikeShroom discharge pages: include them in app0 as well as the data pack.
file(GLOB SPIKESHROOM_FX_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/effects/spikeshroom/*.png")
set(SPIKESHROOM_FX_ARGS "")
foreach(p ${SPIKESHROOM_FX_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND SPIKESHROOM_FX_ARGS FILE assets/game/effects/spikeshroom/${fn} assets/game/effects/spikeshroom/${fn})
endforeach()

file(GLOB PAUSE_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/effects/pause/*.png")
set(PAUSE_ARGS "")
foreach(p ${PAUSE_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND PAUSE_ARGS FILE assets/game/effects/pause/${fn} assets/game/effects/pause/${fn})
endforeach()
file(GLOB POGO_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/ZombiePogo/*_Pogo*__part*.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/ZombiePogoDancer/*_Pogo*__part*.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/ZombiePogoJackson/*_Pogo*__part*.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/ZombiePogoball/*_Pogo*__part*.png")
file(GLOB_RECURSE VEHICLE_THROW_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/*Vehicle*__part*.png")
list(APPEND VEHICLE_THROW_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/effects/zombie_basketball.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/effects/zombie_iceball.png")
set(VEHICLE_THROW_ARGS "")
foreach(p ${VEHICLE_THROW_PNGS})
 file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" ${p})
 list(APPEND VEHICLE_THROW_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB BOSS_HD_FALLBACK_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/BossHD/*/Fallback.png"
     "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/BossHD/*/HeadExitFallback.png"
     "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/BossHD/*/*_driver_*.png")
set(BOSS_HD_FALLBACK_ARGS "")
foreach(p ${BOSS_HD_FALLBACK_PNGS})
 file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" ${p})
 list(APPEND BOSS_HD_FALLBACK_ARGS FILE ${rel} ${rel})
endforeach()
set(POGO_ARGS "")
foreach(p ${POGO_PNGS})
 file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
 list(APPEND POGO_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB ALMANAC_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/almanac/*.png")
set(ALMANAC_ARGS "")
foreach(p ${ALMANAC_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND ALMANAC_ARGS FILE assets/game/almanac/${fn} assets/game/almanac/${fn})
endforeach()

# v159 宝石迷阵原作素材（tools/export_bgh_assets.py 从 pck 导出）
file(GLOB BGH_UI_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/bgh/*.png")
set(BGH_UI_ARGS "")
foreach(p ${BGH_UI_PNGS})
  get_filename_component(fn ${p} NAME)
  list(APPEND BGH_UI_ARGS FILE assets/game/bgh/${fn} assets/game/bgh/${fn})
endforeach()

# v162 保护传送门：tools/bake_portal_art.py 从 pck 的 AdobeAnimate 图集烘焙的
# 三段动画帧条，路径 assets/game/portal/<Shape>/<Clip>__partNNN.png。
# 运行时由 png_sprite_page() 按 "portal/<Shape>/<Clip>.png" 查分页。
file(GLOB PORTAL_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/portal/*/*.png")
set(PORTAL_ARGS "")
foreach(p ${PORTAL_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND PORTAL_ARGS FILE ${rel} ${rel})
endforeach()

# v165 砸罐子：tools/bake_vase_art.py 从同一张 AdobeAnimate 图集烘焙的
# 罐子（Normal/Plant/Zombie，2 帧）与砸罐锤（OpenPot，36 帧）帧条，
# 路径 assets/game/vase/<Name>__partNNN.png。
# 运行时由 png_sprite_page() 按 "vase/<Name>.png" 查分页。
file(GLOB VASE_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/vase/*.png")
set(VASE_ARGS "")
foreach(p ${VASE_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND VASE_ARGS FILE ${rel} ${rel})
endforeach()

# v195 我是僵尸：tools/export_izm_art.py 从 pck 解码的脑子 / 脑子阳光 /
# 分界线条纹，路径 assets/game/izm/*.png。解谜页 40 关插图落在
# assets/game/mode_ui/izm_atlas.png，已由上面的 MODE_UI_PNGS 覆盖。
# build.sh 会在缺图时自动重跑导出（native/assets/ 不入库）。
file(GLOB IZM_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/izm/*.png")
set(IZM_ARGS "")
foreach(p ${IZM_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND IZM_ARGS FILE ${rel} ${rel})
endforeach()


# v185 禅境花园动画：tools/export_zen_reanim_v2.py 按原版 reanim 重烘。
# 路径 assets/game/zen_v2/<key>__partNNN.png，运行时按 "zen_v2/<key>.png" 分页。
# 旧的 zen/{pot,sprout,sprout_idle,tools}（不旋转、中心枢轴、浇水混层）不再进包，
# 目录保留作回滚对照。
file(GLOB DAVE_DIALOG_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/npc/dave/*__part*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/npc/dave/*Bubble*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/npc/dave/CrazyDave_Fallback.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/npc/dave/DaveShopFallback.png"
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/npc/dave/DaveWallnut.png")
set(DAVE_DIALOG_ARGS "")
foreach(p ${DAVE_DIALOG_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND DAVE_DIALOG_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB SETTINGS_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/settings/*.png")
set(SETTINGS_ARGS "")
foreach(p ${SETTINGS_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND SETTINGS_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB ACHIEVEMENT_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/achievements/*.png")
set(ACHIEVEMENT_ARGS "")
foreach(p ${ACHIEVEMENT_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND ACHIEVEMENT_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB ZEN_V2_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zen_v2/*.png")
set(ZEN_ARGS "")
foreach(p ${ZEN_V2_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND ZEN_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB BOSS_EDGAR_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/boss_edgar/*.png")
set(BOSS_EDGAR_ARGS "")
foreach(p ${BOSS_EDGAR_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND BOSS_EDGAR_ARGS FILE ${rel} ${rel})
endforeach()
file(GLOB_RECURSE BOSS_BALL_PNGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/boss_ball/*.png")
set(BOSS_BALL_ARGS "")
foreach(p ${BOSS_BALL_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${p}")
  list(APPEND BOSS_BALL_ARGS FILE ${rel} ${rel})
endforeach()

# One authoritative asset list feeds both external export and optional full VPK.
# 修正资源已并入正式路径，不再有 fixes/ 这一层：
#   僵尸分页在 assets/game/zombies/<Folder>/ 与 assets/game/zombies/<group>/，
#   海蘑菇在 assets/game/plants_anim/seashroom/，宝石迷阵 UI 在 assets/game/ui/beghouled/。
# 这里收集"按 __part 分页加载"的那批，作为外置数据包的权威清单来源。
file(GLOB_RECURSE REPORTED_ZOMBIE_FIX_PNGS
     "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/zombies/*__part*.png"
     "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/plants_anim/seashroom/*.png"
     "${CMAKE_CURRENT_SOURCE_DIR}/assets/game/ui/beghouled/*.png")
set(REPORTED_ZOMBIE_FIX_ARGS "")
foreach(f ${REPORTED_ZOMBIE_FIX_PNGS})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/assets/game" "${f}")
  list(APPEND REPORTED_ZOMBIE_FIX_ARGS FILE ${f} assets/game/${rel})
endforeach()
set(PVZ_RESOURCE_FILES
    ${BOSS_EDGAR_ARGS}
    ${BOSS_BALL_ARGS}
    FILE assets/sce_sys/icon0.png                      sce_sys/icon0.png
    FILE assets/sce_sys/pic0.png                       sce_sys/pic0.png
    FILE assets/sce_sys/livearea/contents/bg.png       sce_sys/livearea/contents/bg.png
    FILE assets/sce_sys/livearea/contents/startup.png  sce_sys/livearea/contents/startup.png
    FILE assets/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
    FILE ../assets-src/almanac/zombie_thumbs.png assets/game/almanac/zombie_thumbs.png
    FILE assets/game/audio/sfx_pcm/sfx.pcm assets/game/audio/sfx_pcm/sfx.pcm
    # Required runtime textures verified by the PSV package reference audit.
    FILE assets/game/TechSun.png assets/game/TechSun.png
    FILE assets/game/menu/silver_sunflower.png assets/game/menu/silver_sunflower.png
    FILE assets/game/menu/gold_sunflower.png assets/game/menu/gold_sunflower.png
    FILE assets/game/pick/puff_cluster_card.png assets/game/pick/puff_cluster_card.png
    FILE assets/game/pick/ConveyorBelt.png assets/game/pick/ConveyorBelt.png
    FILE assets/font.ttf                    assets/font.ttf
    FILE assets/pvz_fzjz.ttf                 assets/pvz_fzjz.ttf
    FILE assets/game/zen/icons/navigation_button.png assets/game/zen/icons/navigation_button.png
    FILE assets/comicbd.ttf                 assets/comicbd.ttf
    ${MODE_UI_ARGS}
    ${STORY_NOTE_ARGS}
    ${SPIKESHROOM_FX_ARGS}
    ${PAUSE_ARGS}
    ${POGO_ARGS}
    ${BOSS_HD_FALLBACK_ARGS}
    ${VEHICLE_THROW_ARGS}
    ${ALMANAC_ARGS}
    ${BGH_UI_ARGS}
    ${PORTAL_ARGS}
    ${VASE_ARGS}
    ${IZM_ARGS}
    FILE assets/impact.ttf                  assets/impact.ttf
    FILE assets/game/loading/background.png assets/game/loading/background.png
    FILE assets/game/loading/logo.png       assets/game/loading/logo.png
    FILE assets/game/loading/dirt.png       assets/game/loading/dirt.png
    FILE assets/game/loading/grass.png      assets/game/loading/grass.png
    FILE assets/game/loading/roll.png       assets/game/loading/roll.png
    FILE assets/game/audio/bgm/SelectorZombieHand.mp3 assets/game/audio/bgm/SelectorZombieHand.mp3
    FILE assets/game/audio/bgm/AdventureFinaleVideo.mp3 assets/game/audio/bgm/AdventureFinaleVideo.mp3
    FILE assets/game/video/adventure_finale.mp4 assets/game/video/adventure_finale.mp4
    FILE assets/game/boot/license.png       assets/game/boot/license.png
    FILE assets/game/boot/popcap_logo.png  assets/game/boot/popcap_logo.png
    FILE assets/game/boot/title_screen.png assets/game/boot/title_screen.png
    FILE assets/game/menu/main_menu.png     assets/game/menu/main_menu.png
    FILE assets/game/menu/classic_background.png assets/game/menu/classic_background.png
    FILE assets/game/menu/wide_background_960x544.png assets/game/menu/wide_background_960x544.png
    FILE assets/game/menu/main_front_960x544.png    assets/game/menu/main_front_960x544.png
    FILE assets/game/menu/challenge_rock.png        assets/game/menu/challenge_rock.png
    FILE assets/game/menu/achievements_pedestal.png assets/game/menu/achievements_pedestal.png
    FILE assets/game/menu/victory_moneybag.png assets/game/menu/victory_moneybag.png
    FILE assets/game/menu/FlagMeter.png assets/game/menu/FlagMeter.png
    FILE assets/game/menu/FlagMeterParts.png assets/game/menu/FlagMeterParts.png
    FILE assets/game/menu/FlagMeterLevelProgress.png assets/game/menu/FlagMeterLevelProgress.png
    FILE assets/game/menu/CarKeys.png assets/game/menu/CarKeys.png
    FILE assets/game/menu/victory_angle.png assets/game/menu/victory_angle.png
    FILE assets/game/menu/woodsign.png assets/game/menu/woodsign.png
    FILE assets/game/menu/almanac.png assets/game/menu/almanac.png
    FILE assets/game/menu/almanac_highlight.png assets/game/menu/almanac_highlight.png
    FILE assets/game/menu/woodsign2.png assets/game/menu/woodsign2.png
    FILE assets/game/menu/woodsign2_press.png assets/game/menu/woodsign2_press.png
    FILE assets/game/menu/woodsign3.png assets/game/menu/woodsign3.png
    FILE assets/game/menu/woodsign3_press.png assets/game/menu/woodsign3_press.png
    FILE assets/game/menu/profile_dialog_full.png assets/game/menu/profile_dialog_full.png
    FILE assets/game/menu/profile_dialog_topleft.png assets/game/menu/profile_dialog_topleft.png
    FILE assets/game/menu/profile_dialog_topmiddle.png assets/game/menu/profile_dialog_topmiddle.png
    FILE assets/game/menu/profile_dialog_topright.png assets/game/menu/profile_dialog_topright.png
    FILE assets/game/menu/profile_dialog_centerleft.png assets/game/menu/profile_dialog_centerleft.png
    FILE assets/game/menu/profile_dialog_centermiddle.png assets/game/menu/profile_dialog_centermiddle.png
    FILE assets/game/menu/profile_dialog_centerright.png assets/game/menu/profile_dialog_centerright.png
    FILE assets/game/menu/profile_dialog_bottomleft.png assets/game/menu/profile_dialog_bottomleft.png
    FILE assets/game/menu/profile_dialog_bottommiddle.png assets/game/menu/profile_dialog_bottommiddle.png
    FILE assets/game/menu/profile_dialog_bottomright.png assets/game/menu/profile_dialog_bottomright.png
    FILE assets/game/menu/profile_dialog_header.png assets/game/menu/profile_dialog_header.png
    FILE assets/game/menu/profile_dialog_button_left.png assets/game/menu/profile_dialog_button_left.png
    FILE assets/game/menu/profile_dialog_button_middle.png assets/game/menu/profile_dialog_button_middle.png
    FILE assets/game/menu/profile_dialog_button_right.png assets/game/menu/profile_dialog_button_right.png
    FILE assets/game/menu/zen_garden.png assets/game/menu/zen_garden.png
    FILE assets/game/menu/zen_garden_highlight.png assets/game/menu/zen_garden_highlight.png
    FILE assets/game/menu/plantspeechbubble.png assets/game/menu/plantspeechbubble.png
    FILE assets/game/menu/waterdrop.png assets/game/menu/waterdrop.png
    ${ZEN_ARGS}
    ${ACHIEVEMENT_ARGS}
    ${SETTINGS_ARGS}
    ${DAVE_DIALOG_ARGS}
    FILE assets/game/zen/bg/aquarium.png assets/game/zen/bg/aquarium.png
    FILE assets/game/zen/bg/greenhouse.png assets/game/zen/bg/greenhouse.png
    FILE assets/game/zen/bg/mushroom_garden.png assets/game/zen/bg/mushroom_garden.png
    FILE assets/game/zen/icons/Fertilizer.png assets/game/zen/icons/Fertilizer.png
    FILE assets/game/zen/icons/Phonograph.png assets/game/zen/icons/Phonograph.png
    FILE assets/game/zen/icons/WateringCan.png assets/game/zen/icons/WateringCan.png
    FILE assets/game/zen/icons/WateringCanGold.png assets/game/zen/icons/WateringCanGold.png
    FILE assets/game/zen/icons/Zen_GardenGlove.png assets/game/zen/icons/Zen_GardenGlove.png
    FILE assets/game/zen/icons/Zen_MoneySign.png assets/game/zen/icons/Zen_MoneySign.png
    FILE assets/game/zen/icons/Zen_WheelBarrow.png assets/game/zen/icons/Zen_WheelBarrow.png
    FILE assets/game/zen/icons/bug_spray.png assets/game/zen/icons/bug_spray.png
    FILE assets/game/zen/icons/chocolate.png assets/game/zen/icons/chocolate.png
    FILE assets/game/zen/icons/present.png assets/game/zen/icons/present.png
    FILE assets/game/zen/icons/present_open.png assets/game/zen/icons/present_open.png
    FILE assets/game/zen/icons/ShovelBank.png assets/game/zen/icons/ShovelBank.png
    FILE assets/game/zen/icons/Zen_NextGarden.png assets/game/zen/icons/Zen_NextGarden.png
    FILE assets/game/zen/icons/plantspeechbubble.png assets/game/zen/icons/plantspeechbubble.png
    FILE assets/game/zen/icons/waterdrop.png assets/game/zen/icons/waterdrop.png
    FILE assets/game/zen/icons/zen_need_icons.png assets/game/zen/icons/zen_need_icons.png
    FILE assets/game/menu/classic_store.png assets/game/menu/classic_store.png
    FILE assets/game/menu/zenshopbutton_highlight.png assets/game/menu/zenshopbutton_highlight.png
    FILE assets/game/menu/options_highlight.png assets/game/menu/options_highlight.png
    FILE assets/game/menu/help_highlight.png assets/game/menu/help_highlight.png
    FILE assets/game/menu/challenge_rock_highlight.png assets/game/menu/challenge_rock_highlight.png
    FILE assets/game/menu/adventure_0.png   assets/game/menu/adventure_0.png
    FILE assets/game/menu/adventure_1.png   assets/game/menu/adventure_1.png
    FILE assets/game/menu/classic_adventure.png assets/game/menu/classic_adventure.png
    FILE assets/game/menu/classic_adventure_highlight.png assets/game/menu/classic_adventure_highlight.png
    FILE assets/game/menu/mode_minigames.png assets/game/menu/mode_minigames.png
    FILE assets/game/menu/mode_puzzle.png assets/game/menu/mode_puzzle.png
    FILE assets/game/menu/mode_survival.png assets/game/menu/mode_survival.png
    FILE assets/game/menu/mode_minigames_highlight.png assets/game/menu/mode_minigames_highlight.png
    FILE assets/game/menu/mode_puzzle_highlight.png assets/game/menu/mode_puzzle_highlight.png
    FILE assets/game/menu/mode_survival_highlight.png assets/game/menu/mode_survival_highlight.png
    FILE assets/game/menu/options.png assets/game/menu/options.png
    FILE assets/game/menu/help.png assets/game/menu/help.png
    FILE assets/game/menu/quit_0.png assets/game/menu/quit_0.png
    FILE assets/game/menu/quit_1.png assets/game/menu/quit_1.png
    FILE assets/game/modes/ChapterSelectBackground.png assets/game/modes/ChapterSelectBackground.png
    FILE assets/game/modes/MiniGame.png assets/game/modes/MiniGame.png
    FILE assets/game/modes/PuzzleGame.png assets/game/modes/PuzzleGame.png
    FILE assets/game/modes/SurvivalIcon.png assets/game/modes/SurvivalIcon.png
    FILE assets/game/modes/SurvivalClassic.png assets/game/modes/SurvivalClassic.png
    FILE assets/game/modes/Endless_LEVEL_A001.png assets/game/modes/Endless_LEVEL_A001.png
    FILE assets/game/modes/Endless_LEVEL_A002.png assets/game/modes/Endless_LEVEL_A002.png
    FILE assets/game/modes/MiniGames_LEVEL_0001.png assets/game/modes/MiniGames_LEVEL_0001.png
    FILE assets/game/modes/MiniGames_LEVEL_0002.png assets/game/modes/MiniGames_LEVEL_0002.png
    FILE assets/game/modes/MiniGames_LEVEL_0003.png assets/game/modes/MiniGames_LEVEL_0003.png
    FILE assets/game/modes/MiniGames_LEVEL_0004.png assets/game/modes/MiniGames_LEVEL_0004.png
    FILE assets/game/modes/MiniGames_LEVEL_0005.png assets/game/modes/MiniGames_LEVEL_0005.png
    FILE assets/game/modes/MiniGames_LEVEL_0006.png assets/game/modes/MiniGames_LEVEL_0006.png
    FILE assets/game/modes/MiniGames_LEVEL_0007.png assets/game/modes/MiniGames_LEVEL_0007.png
    FILE assets/game/modes/MiniGames_LEVEL_0008.png assets/game/modes/MiniGames_LEVEL_0008.png
    FILE assets/game/modes/MiniGames_LEVEL_0009.png assets/game/modes/MiniGames_LEVEL_0009.png
    FILE assets/game/modes/Challenge_LEVEL_A001.png assets/game/modes/Challenge_LEVEL_A001.png
    FILE assets/game/modes/Challenge_LEVEL_A002.png assets/game/modes/Challenge_LEVEL_A002.png
    FILE assets/game/modes/Challenge_LEVEL_A003.png assets/game/modes/Challenge_LEVEL_A003.png
    FILE assets/game/modes/Challenge_LEVEL_A004.png assets/game/modes/Challenge_LEVEL_A004.png
    FILE assets/game/modes/Challenge_LEVEL_A005.png assets/game/modes/Challenge_LEVEL_A005.png
    FILE assets/game/modes/Challenge_LEVEL_A006.png assets/game/modes/Challenge_LEVEL_A006.png
    FILE assets/game/modes/Challenge_LEVEL_A007.png assets/game/modes/Challenge_LEVEL_A007.png
    FILE assets/game/modes/Challenge_LEVEL_A008.png assets/game/modes/Challenge_LEVEL_A008.png
    FILE assets/game/modes/Challenge_LEVEL_A009.png assets/game/modes/Challenge_LEVEL_A009.png
    FILE assets/game/pick/PacketBankPanel.png assets/game/pick/PacketBankPanel.png
    FILE assets/game/pick/PacketBankCardSort.png assets/game/pick/PacketBankCardSort.png
    FILE assets/game/pick/SeedBank.png assets/game/pick/SeedBank.png
    FILE assets/game/pick/PickerSunPanel.png assets/game/pick/PickerSunPanel.png
    FILE assets/game/pick/PickerSlotBar.png assets/game/pick/PickerSlotBar.png
    FILE assets/game/pick/BattleCardSlot.png assets/game/pick/BattleCardSlot.png
    FILE assets/game/pick/BattleSunBar.png assets/game/pick/BattleSunBar.png
    FILE assets/game/pick/GridFocus.png assets/game/pick/GridFocus.png
    FILE assets/game/pick/GridArrow.png assets/game/pick/GridArrow.png
    FILE assets/game/pick/BattleShovel.png assets/game/pick/BattleShovel.png
    FILE assets/game/pick/CobCannonTarget.png assets/game/pick/CobCannonTarget.png
    FILE assets/game/pick/CobCannonTargetShadow.png assets/game/pick/CobCannonTargetShadow.png
    FILE assets/game/pick/PacketNormal.png assets/game/pick/PacketNormal.png
    FILE assets/game/shop/BGshop.png assets/game/shop/BGshop.png
    FILE assets/game/shop/BGshopCar.png assets/game/shop/BGshopCar.png
    FILE assets/game/shop/CoinCollect.png assets/game/shop/CoinCollect.png
    FILE assets/game/shop/NutBandaging.png assets/game/shop/NutBandaging.png
    FILE assets/game/shop/PacketSlot.png assets/game/shop/PacketSlot.png
    FILE assets/game/shop/Pitchfork.png assets/game/shop/Pitchfork.png
    FILE assets/game/shop/PitchforkSun.png assets/game/shop/PitchforkSun.png
    FILE assets/game/shop/PotReplacement.png assets/game/shop/PotReplacement.png
    FILE assets/game/shop/StoreHatchbackOpen.png assets/game/shop/StoreHatchbackOpen.png
    FILE assets/game/shop/StoreMainMenuButton.png assets/game/shop/StoreMainMenuButton.png
    FILE assets/game/shop/StoreNextButton.png assets/game/shop/StoreNextButton.png
    FILE assets/game/shop/StorePrevButton.png assets/game/shop/StorePrevButton.png
    FILE assets/game/shop/StorePriceTag.png assets/game/shop/StorePriceTag.png
    FILE assets/game/shop/StoreSign.png assets/game/shop/StoreSign.png
    FILE assets/game/shop/SunCollect.png assets/game/shop/SunCollect.png
    FILE assets/game/shop/ShovelDiamond.png assets/game/shop/ShovelDiamond.png
    FILE assets/game/shop/MowerSun.png assets/game/shop/MowerSun.png
    FILE assets/game/shop/shop_icons.png assets/game/shop/shop_icons.png
    FILE assets/game/shop/DaveShopBG.png assets/game/shop/DaveShopBG.png
    FILE assets/game/shop/DaveShopCar.png assets/game/shop/DaveShopCar.png
    FILE assets/game/shop/DaveShopSign.png assets/game/shop/DaveShopSign.png
    FILE assets/game/shop/DaveShopPriceTag.png assets/game/shop/DaveShopPriceTag.png
    FILE assets/game/shop/DaveShopMenuButton.png assets/game/shop/DaveShopMenuButton.png
    FILE assets/game/shop/DaveShopNextButton.png assets/game/shop/DaveShopNextButton.png
    FILE assets/game/shop/DaveShopPrevButton.png assets/game/shop/DaveShopPrevButton.png
    FILE assets/game/shop/DaveShopBubble.png assets/game/shop/DaveShopBubble.png
    FILE assets/game/shop/CrazyDaveStand.png assets/game/shop/CrazyDaveStand.png
    FILE assets/game/shop/DaveIdleAtlas.png assets/game/shop/DaveIdleAtlas.png
    FILE assets/game/shop/orig_icons.png assets/game/shop/orig_icons.png
    FILE assets/game/rake/Rake.png assets/game/rake/Rake.png
    FILE assets/game/rake/RakeSun.png assets/game/rake/RakeSun.png
    FILE assets/game/pick/plant_cards_original.png assets/game/pick/plant_cards_original.png
    # v268：盛水陶盆卡面（用户手绘），主路径与回退路径共用这一张。
    FILE assets/game/pick/water_pot_card.png assets/game/pick/water_pot_card.png
    FILE ../assets-src/grave_obstacles.png          assets/game/grave_obstacles.png
    FILE ../assets-src/rise_dirt.png                assets/game/rise_dirt.png
    FILE assets/game/pick/PacketSilhouette.png assets/game/pick/PacketSilhouette.png
    FILE assets/game/pick/PacketBankButton.png assets/game/pick/PacketBankButton.png
    # v135：灰卡改由运行时降饱和生成（src/rendering/sprite_desaturate.c），
    # 不再打包 pick_gray/ 的两张预烘焙图；磁盘副本暂留作对照样本，不删除。
    FILE assets/game/bg_frontlawn.png       assets/game/bg_frontlawn.png
    FILE assets/game/bg_frontlawn_day.png   assets/game/bg_frontlawn_day.png
    FILE assets/game/bg_dave_highland_day_psv.png assets/game/bg_dave_highland_day_psv.png
    # mode_ui/*.png 已由上面的 MODE_UI_PNGS glob 逐 FILE 注入（本表第 291 行
    # 展开 ${MODE_UI_ARGS}）；这里再显式列 dave_day/night/snow 会让 vita_create_vpk
    # 往 zip 里加同名条目，报 "File already exists" → 打包失败(255)。
    FILE assets/game/bg_dave_highland_night_psv.png assets/game/bg_dave_highland_night_psv.png
    FILE assets/game/bg_dave_highland_snow_psv.png assets/game/bg_dave_highland_snow_psv.png
    FILE assets/game/bg_frontlawn_night.png assets/game/bg_frontlawn_night.png
    FILE assets/game/bg_frontlawn_cold.png            assets/game/bg_frontlawn_cold.png
    FILE assets/game/bg_frontlawn_cold_big.png        assets/game/bg_frontlawn_cold_big.png
    FILE assets/game/bg_frontlawn_night_cold.png      assets/game/bg_frontlawn_night_cold.png
    FILE assets/game/bg_frontlawn_night_cold_big.png  assets/game/bg_frontlawn_night_cold_big.png
    FILE assets/game/bg_chess.png  assets/game/bg_chess.png
    FILE assets/game/bg_vampire.png  assets/game/bg_vampire.png
    FILE assets/game/bg_heaven.png  assets/game/bg_heaven.png
    FILE assets/game/bg_frontlawn_big.png  assets/game/bg_frontlawn_big.png
    FILE assets/game/bg_frontlawn_night_big.png  assets/game/bg_frontlawn_night_big.png
    FILE assets/game/bg_frontlawn_night_empty.png  assets/game/bg_frontlawn_night_empty.png
    FILE assets/game/bg_outside_frontlawn.png  assets/game/bg_outside_frontlawn.png
    FILE assets/game/bg_outside_frontlawn_night.png  assets/game/bg_outside_frontlawn_night.png
    FILE assets/game/bg_backyard.png              assets/game/bg_backyard.png
    FILE assets/game/bg_backyard_night.png        assets/game/bg_backyard_night.png
    FILE assets/game/bg_backyard_full.png         assets/game/bg_backyard_full.png
    FILE assets/game/bg_backyard_night_full.png   assets/game/bg_backyard_night_full.png
    FILE assets/game/bg_roof.png                 assets/game/bg_roof.png
    FILE assets/game/bg_roof_night.png           assets/game/bg_roof_night.png
    FILE assets/game/bg_treasure_frontlawn.png    assets/game/bg_treasure_frontlawn.png
    FILE assets/game/bg_treasure_frontlawn_night.png assets/game/bg_treasure_frontlawn_night.png
    FILE assets/game/bg_treasure_backyard.png     assets/game/bg_treasure_backyard.png
    FILE assets/game/bg_treasure_backyard_night.png assets/game/bg_treasure_backyard_night.png
    FILE assets/game/bg_undead_lawn.png           assets/game/bg_undead_lawn.png
    FILE assets/game/bg_undead_halflawn.png       assets/game/bg_undead_halflawn.png
    FILE assets/game/bg_undead_empty.png          assets/game/bg_undead_empty.png
    FILE assets/game/bg_undead_broken.png         assets/game/bg_undead_broken.png
    FILE assets/game/bg_threepart.png                 assets/game/bg_threepart.png
    FILE assets/game/bg_threepart_night.png           assets/game/bg_threepart_night.png
    FILE assets/game/bg_lab.png                       assets/game/bg_lab.png
    FILE assets/game/bg_lab_alert.png                 assets/game/bg_lab_alert.png
    FILE assets/game/bg_lab_ruins.png                 assets/game/bg_lab_ruins.png
    FILE assets/game/bg_lab_alert_ruins.png           assets/game/bg_lab_alert_ruins.png
    FILE assets/game/bg_magic_garden.png              assets/game/bg_magic_garden.png
    FILE assets/game/bg_magic_garden_night.png        assets/game/bg_magic_garden_night.png
    FILE assets/game/bg_magic_pool.png                assets/game/bg_magic_pool.png
    FILE assets/game/bg_magic_pool_night.png          assets/game/bg_magic_pool_night.png    FILE assets/game/plants_atlas.png      assets/game/plants_atlas.png
    FILE assets/game/MelonpultSplats.png assets/game/MelonpultSplats.png
    FILE assets/game/WinterMelonSplats.png assets/game/WinterMelonSplats.png
    FILE assets/game/GoldMelonpultParticles.png assets/game/GoldMelonpultParticles.png
    FILE assets/game/FireballParticles.png assets/game/FireballParticles.png
    FILE assets/game/ProjectileButter.png assets/game/ProjectileButter.png
    FILE assets/game/SunFirePea.png assets/game/SunFirePea.png
    FILE assets/game/SunCactusSpike.png assets/game/SunCactusSpike.png
    FILE assets/game/ProjectilePuffShroomPuff.png assets/game/ProjectilePuffShroomPuff.png
    FILE assets/game/ProjectileGloompult.png assets/game/ProjectileGloompult.png
    FILE assets/game/PeaSplats.png assets/game/PeaSplats.png
    FILE assets/game/SnowPeaSplats.png assets/game/SnowPeaSplats.png
    FILE assets/game/StarSplats.png assets/game/StarSplats.png
    FILE assets/game/SnowStarSplats.png assets/game/SnowStarSplats.png
    FILE assets/game/ZombiePeaSplats.png assets/game/ZombiePeaSplats.png
    FILE assets/game/butter_splat.png      assets/game/butter_splat.png
    FILE assets/game/ZombieHeadGrossout.png assets/game/ZombieHeadGrossout.png
    FILE assets/game/zombies_won.png   assets/game/zombies_won.png
    FILE assets/game/proj_atlas.png        assets/game/proj_atlas.png
    FILE assets/game/fire_pea.png          assets/game/fire_pea.png
    FILE assets/game/fire_pea_queen.png    assets/game/fire_pea_queen.png
    FILE assets/game/fire_splat.png        assets/game/fire_splat.png
    FILE assets/game/ExplosionCloud.png   assets/game/ExplosionCloud.png
    FILE assets/game/ExplosionPowie.png   assets/game/ExplosionPowie.png
    FILE assets/game/ExplosionPowiePea.png assets/game/ExplosionPowiePea.png
    FILE assets/game/SunBoomExplosionPowie.png assets/game/SunBoomExplosionPowie.png
    FILE assets/game/ImitaterClouds.png assets/game/ImitaterClouds.png
    FILE assets/game/ImitaterPuffs.png assets/game/ImitaterPuffs.png
    FILE assets/game/Doom.png assets/game/Doom.png
    FILE assets/game/DoomShroomExplosionBase.png assets/game/DoomShroomExplosionBase.png
    FILE assets/game/DoomShroomExplosionStem.png assets/game/DoomShroomExplosionStem.png
    FILE assets/game/DoomShroomExplosionTop.png assets/game/DoomShroomExplosionTop.png
    FILE assets/game/DoomShroomF_Explosion_Base.png assets/game/DoomShroomF_Explosion_Base.png
    FILE assets/game/DoomShroomF_Explosion_Stem.png assets/game/DoomShroomF_Explosion_Stem.png
    FILE assets/game/DoomShroomF_Explosion_Top.png assets/game/DoomShroomF_Explosion_Top.png
    FILE assets/game/DoomShroomGaExplosionBase.png assets/game/DoomShroomGaExplosionBase.png
    FILE assets/game/DoomShroomGaExplosionStem.png assets/game/DoomShroomGaExplosionStem.png
    FILE assets/game/DoomShroomGaExplosionTop.png assets/game/DoomShroomGaExplosionTop.png
    FILE assets/game/HypnoDoom.png assets/game/HypnoDoom.png
    FILE assets/game/HypnoDoomShroom_Explosion_Base.png assets/game/HypnoDoomShroom_Explosion_Base.png
    FILE assets/game/HypnoDoomShroom_Explosion_Stem.png assets/game/HypnoDoomShroom_Explosion_Stem.png
    FILE assets/game/HypnoDoomShroom_Explosion_Top.png assets/game/HypnoDoomShroom_Explosion_Top.png
    FILE assets/game/TabooDoomShroomExplosionBase.png assets/game/TabooDoomShroomExplosionBase.png
    FILE assets/game/TabooDoomShroomExplosionStem.png assets/game/TabooDoomShroomExplosionStem.png
    FILE assets/game/TabooDoomShroomExplosionTop.png assets/game/TabooDoomShroomExplosionTop.png
    FILE assets/game/Icetrap.png           assets/game/Icetrap.png
    FILE assets/game/SnowPeaParticles.png  assets/game/SnowPeaParticles.png
    FILE assets/game/sod1.png              assets/game/sod1.png
    FILE assets/game/sod3.png              assets/game/sod3.png
    FILE assets/game/sod5.png              assets/game/sod5.png
    FILE assets/game/zombie_walk.png        assets/game/zombie_walk.png
    ${ZOMBIE_ARGS}
    ${ZOMBIE_HEAD_ARGS}
    FILE assets/game/mower.png              assets/game/mower.png
    # v278 泳池 / 屋顶清洁车立绘（维护者提供的高清成图，白底已抠成 alpha）。
    # 权威源在 assets-src/（人工素材不可重建），这里打进 VPK 供
    # render.c 的 S_POOL_CLEANER / S_ROOF_CLEANER 使用。
    FILE ../assets-src/pool_cleaner.png     assets/game/pool_cleaner.png
    FILE ../assets-src/roof_cleaner.png     assets/game/roof_cleaner.png
    FILE assets/game/pea.png                assets/game/pea.png
    FILE assets/game/snowpea.png            assets/game/snowpea.png
    FILE assets/game/sun.png                assets/game/sun.png
    # v305 灵感菇产出的金色感叹号（用户提供 235x911 透明底 PNG）
    FILE assets/game/Inspiration.png       assets/game/Inspiration.png
    # v118 钱袋 HUD 横幅（维护者提供 307x72 2x 图，运行时缩到高 37）。
    # 人工素材不可重建，权威源放 assets-src/（入库）；native/assets/game/ 只是运行副本。
    FILE ../assets-src/coin_bank.png        assets/game/coin_bank.png
    # v121 掉落钱币原版 PvZ1 reanim 分件（杂交版 pck 的 Effect/Coin/*.tscn
    # MediaReplace 就点名这几张）。权威源在 assets-src/coin_parts/（入库），
    # 这里把运行时用到的 13 张打进 VPK；coin_shading 一张留档备用（原版
    # reanim 的第四层落地阴影，当前渲染没画），暂不打包。
    # v228：补上 coin_gold2 / coin_silver2 —— 币面翻到过中线时那条 4x41
    # 厚度断面，少了它币会在最窄的一帧"凭空消失"。
    FILE ../assets-src/coin_parts/CoinGlow.png          assets/game/coin_parts/CoinGlow.png
    FILE ../assets-src/coin_parts/coin_gold_dollar.png  assets/game/coin_parts/coin_gold_dollar.png
    FILE ../assets-src/coin_parts/coin_black_gold.png   assets/game/coin_parts/coin_black_gold.png
    FILE ../assets-src/coin_parts/coin_gold2.png        assets/game/coin_parts/coin_gold2.png
    FILE ../assets-src/coin_parts/coin_silver_dollar.png assets/game/coin_parts/coin_silver_dollar.png
    FILE ../assets-src/coin_parts/coin_black.png        assets/game/coin_parts/coin_black.png
    FILE ../assets-src/coin_parts/coin_silver2.png      assets/game/coin_parts/coin_silver2.png
    FILE ../assets-src/coin_parts/Diamond.png           assets/game/coin_parts/Diamond.png
    FILE ../assets-src/coin_parts/Diamond_shine1.png    assets/game/coin_parts/Diamond_shine1.png
    FILE ../assets-src/coin_parts/Diamond_shine2.png    assets/game/coin_parts/Diamond_shine2.png
    FILE ../assets-src/coin_parts/Diamond_shine3.png    assets/game/coin_parts/Diamond_shine3.png
    FILE ../assets-src/coin_parts/Diamond_shine4.png    assets/game/coin_parts/Diamond_shine4.png
    FILE ../assets-src/coin_parts/Diamond_shine5.png    assets/game/coin_parts/Diamond_shine5.png
    FILE assets/game/shadow.png             assets/game/shadow.png
    FILE assets/game/char_shadow.png        assets/game/char_shadow.png
    # v190 亡语坑洞图集（tools/export_zombie_crater_art.py 从 pck 的 Crater 角色导出）
    FILE assets/game/zombie_craters.png     assets/game/zombie_craters.png
    ${REPORTED_ZOMBIE_FIX_ARGS}
    FILE ../assets-src/placed_ladder.png assets/game/placed_ladder.png
    FILE ../assets-src/duckytube.png        assets/game/duckytube.png
    FILE ../assets-src/projectile_spike_magic.png assets/game/projectile_spike_magic.png
)
option(PVZ_EMBED_GAME_ASSETS "Embed game resources for standalone/debug installs" OFF)
# v365（用户 2026-12-05）：默认 ON —— 数据包一律走外置，VPK 只带 eboot + sce_sys
# + pick 两张小图（约 2.9 MiB）。需要临时内嵌时传 -DPVZ_VPK_SLIM=OFF。
# v363（用户 2026-12-03）：纯 shell 形态。开启后 BossHD / giant_death_p8 这类大件
# 不再重复打进 VPK（外置数据包里已有），VPK 回到 ~3MB；pick/GridFocus|Arrow 两张
# 小图仍随代码走，与 11-30 那版口径一致。
option(PVZ_VPK_SLIM "Shell-only VPK: keep large asset groups in the external data package" ON)
set(PVZ_SHELL_FILES "")
set(PVZ_EXTERNAL_MANIFEST "")
list(LENGTH PVZ_RESOURCE_FILES PVZ_RESOURCE_LENGTH)
set(PVZ_RESOURCE_AT 0)
while(PVZ_RESOURCE_AT LESS PVZ_RESOURCE_LENGTH)
    list(GET PVZ_RESOURCE_FILES ${PVZ_RESOURCE_AT} PVZ_RESOURCE_TAG)
    if(NOT PVZ_RESOURCE_TAG STREQUAL "FILE")
        message(FATAL_ERROR "Invalid VPK resource list near ${PVZ_RESOURCE_TAG}")
    endif()
    math(EXPR PVZ_RESOURCE_SRC_AT "${PVZ_RESOURCE_AT}+1")
    math(EXPR PVZ_RESOURCE_DST_AT "${PVZ_RESOURCE_AT}+2")
    list(GET PVZ_RESOURCE_FILES ${PVZ_RESOURCE_SRC_AT} PVZ_RESOURCE_SRC)
    list(GET PVZ_RESOURCE_FILES ${PVZ_RESOURCE_DST_AT} PVZ_RESOURCE_DST)
    get_filename_component(PVZ_RESOURCE_ABS "${PVZ_RESOURCE_SRC}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(PVZ_RESOURCE_DST MATCHES "^assets/")
        string(APPEND PVZ_EXTERNAL_MANIFEST "${PVZ_RESOURCE_ABS}\t${PVZ_RESOURCE_DST}\n")
        # Keep the new cockpit layers and resident HD preview with code updates.
        # v363：PVZ_VPK_SLIM=ON 时这些大件留在外置数据包，只保留 pick 两张小图。
        set(PVZ_RESOURCE_IN_VPK FALSE)
        if(PVZ_RESOURCE_DST MATCHES "^assets/game/pick/Grid(Focus|Arrow)[.]png$")
            set(PVZ_RESOURCE_IN_VPK TRUE)
        elseif(NOT PVZ_VPK_SLIM AND (PVZ_RESOURCE_DST MATCHES "^assets/game/zombies/BossHD/"
               OR PVZ_RESOURCE_DST MATCHES "^assets/game/zombies/giant_death_p8/ZombieGargantuar(GD)?_(Water)?Death"))
            set(PVZ_RESOURCE_IN_VPK TRUE)
        endif()
        if(PVZ_RESOURCE_IN_VPK)
            list(APPEND PVZ_SHELL_FILES FILE ${PVZ_RESOURCE_SRC} ${PVZ_RESOURCE_DST})
        endif()
    else()
        list(APPEND PVZ_SHELL_FILES FILE ${PVZ_RESOURCE_SRC} ${PVZ_RESOURCE_DST})
    endif()
    math(EXPR PVZ_RESOURCE_AT "${PVZ_RESOURCE_AT}+3")
endwhile()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/external_assets.tsv" "${PVZ_EXTERNAL_MANIFEST}")
if(PVZ_EMBED_GAME_ASSETS)
    set(PVZ_INSTALL_FILES ${PVZ_RESOURCE_FILES})
else()
    set(PVZ_INSTALL_FILES ${PVZ_SHELL_FILES})
endif()
# v395：ATTRIBUTE2=12 = 扩展内存属性，MAIN 池 256MiB → 365MiB。
# 配合 main.c 的 _newlib_heap_size_user（newlib 堆 128→192MiB）——
# 128MiB 固定堆在战斗末期被打满（decoded 页缓存 + 战斗本体），
# 曾导致贴图加载失败（植物隐形）与存档 malloc 失败（胜利白屏楔死）。
set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} eboot.bin
    VERSION ${VITA_VERSION}
    NAME "${VITA_APP_NAME}"
    ${PVZ_INSTALL_FILES}
)

option(PVZ_DECODED_PAGE_CACHE "Bounded decoded animation pages in user RAM" ON)
if(PVZ_DECODED_PAGE_CACHE)
 target_compile_definitions(pvzhyb PRIVATE PVZ_DECODED_PAGE_CACHE=1)
endif()

option(PVZ_PNG_DECODE_WORKER "Decode P8 animation pages on a background thread" ON)
if(PVZ_PNG_DECODE_WORKER)
 target_compile_definitions(pvzhyb PRIVATE PVZ_PNG_DECODE_WORKER=1)
endif()

option(PVZ_COMPACT_PALETTE "Move new P8 palettes into 4KiB GPU-visible user blocks" ON)
if(PVZ_COMPACT_PALETTE)
 target_compile_definitions(pvzhyb PRIVATE PVZ_COMPACT_PALETTE=1)
 set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=gpu_alloc")
endif()
option(PVZ_GPU_ARENA "T40 dual-tier GPU texture arena (256B extents, CDRAM hot + USER overflow)" ON)
if(PVZ_GPU_ARENA)
 target_compile_definitions(pvzhyb PRIVATE PVZ_GPU_ARENA=1)
 if(NOT PVZ_COMPACT_PALETTE)
  set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=gpu_alloc")
 endif()
 set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=gpu_free")
endif()
if(PVZ_PERF_STATS OR PVZ_ASSET_LOAD_DIAGNOSTICS OR PVZ_COMPACT_PALETTE)
 set_property(TARGET pvzhyb APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=vita2d_create_empty_texture -Wl,--wrap=vita2d_create_empty_texture_format")
endif()
