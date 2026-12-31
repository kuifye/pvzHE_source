@echo off
REM Build a host probe with MSVC (no MinGW/gcc on this machine).
REM Usage: build_msvc.bat <probe.c>
setlocal
call "D:\app\vscode\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (
  echo vcvars64.bat not found
  exit /b 1
)
cd /d "%~dp0"
set SRC=..\..\native\src
set PROBE_SRC=%~1
set PROBE=%~n1
if not exist build mkdir build
cl /nologo /std:c11 /utf-8 /O1 /w ^
  /I"%SRC%" /I"%SRC%\battle" /I"%SRC%\animation" /I"%SRC%\scenes" ^
  /I"%SRC%\platform" /I"%SRC%\rendering" /I"%SRC%\gameplay" /I"%SRC%\debug" ^
  /Fe:build\%PROBE%.exe /Fo:build\%PROBE%.obj ^
  "%PROBE_SRC%" fixtures\battle_zombies_legacy.c ^
  "%SRC%\battle\battle_zombies.c" "%SRC%\battle\battle_damage.c" ^
  "%SRC%\battle\battle_plants.c" "%SRC%\animation\plant_visual_action.c" ^
  "%SRC%\battle\battle_world.c" "%SRC%\battle\battle_common.c" ^
  "%SRC%\battle\battle_vase.c" ^
  "%SRC%\battle\battle_entities.c" "%SRC%\battle\battle_projectiles.c" ^
  "%SRC%\battle\battle_collision.c" "%SRC%\battle\battle_projectile_policy.c" ^
  "%SRC%\gameplay\plant_behavior.c" "%SRC%\animation\animation_clip.c"
if errorlevel 1 exit /b 1
echo built: build\%PROBE%.exe
