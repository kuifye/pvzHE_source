import sys

def patch(path, pairs):
    raw = open(path, encoding='utf-8', newline='').read()
    nl = '\r\n' if '\r\n' in raw else '\n'
    s = raw.replace('\r\n', '\n')
    for i, (old, new) in enumerate(pairs):
        assert old in s, f'{path}: anchor {i} missing: {old[:60]!r}'
        assert s.count(old) == 1, f'{path}: anchor {i} not unique ({s.count(old)}x): {old[:60]!r}'
        s = s.replace(old, new, 1)
    open(path, 'w', encoding='utf-8', newline='').write(s.replace('\n', nl))
    print('OK', path)

B = '/home/x99/pvz-portable/src/SexyAppFramework'

# ---------------- SexyAppBase.cpp ----------------
patch(B + '/SexyAppBase.cpp', [
    # 1. includes
    ('#ifdef __SWITCH__\n#include <switch.h>\n#include <locale>\n#include <codecvt>\n#elif defined(__EMSCRIPTEN__)',
     '#ifdef __SWITCH__\n#include <switch.h>\n#include <locale>\n#include <codecvt>\n#elif defined(__vita__)\n#include <vitasdk.h>\n#elif defined(__EMSCRIPTEN__)'),
    # 2. resource dir
    ('#ifdef __SWITCH__\n\tmResourceDir = "sdmc:/switch/PvZPortable/";\n',
     '#ifdef __SWITCH__\n\tmResourceDir = "sdmc:/switch/PvZPortable/";\n#elif defined(__vita__)\n\tmResourceDir = "ux0:/data/PvZPortable/";\n'),
    # 3. windowed default
    ('#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__)\n\tmIsWindowed = false;',
     '#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__) || defined(__vita__)\n\tmIsWindowed = false;'),
    # 4. force fullscreen
    ('#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__)\n\tmForceFullscreen = true;',
     '#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__) || defined(__vita__)\n\tmForceFullscreen = true;'),
    # 5. screen mode registry skip
    ('#if !defined(__IPHONEOS__) && (!defined(__ANDROID__) || defined(__TERMUX__)) && !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)',
     '#if !defined(__IPHONEOS__) && (!defined(__ANDROID__) || defined(__TERMUX__)) && !defined(__SWITCH__) && !defined(__EMSCRIPTEN__) && !defined(__vita__)'),
    # 6. MsgBox
    ('#ifdef __SWITCH__\n\tErrorApplicationConfig c;\n\terrorApplicationCreate(&c, theTitle.c_str(), theText.c_str());\n\terrorApplicationShow(&c);\n#endif\n\n\tEndPopup();\n\n\treturn 0;',
     '#ifdef __SWITCH__\n\tErrorApplicationConfig c;\n\terrorApplicationCreate(&c, theTitle.c_str(), theText.c_str());\n\terrorApplicationShow(&c);\n#elif defined(__vita__)\n\tSceCommonDialogMsgDialogParam p;\n\tsceCommonDialogMsgDialogParamInit(&p);\n\tp.mode = SCE_MSG_DIALOG_MODE_ERROR_CODE;\n\tsceCommonDialogSetErrorMsgCode(&p, theText.c_str());\n\tsceCommonDialogMsgDialogShow(&p);\n\twhile (sceCommonDialogMsgDialogGetState(&p) != SCE_COMMON_DIALOG_STATE_FINISHED)\n\t\tsceKernelDelayThread(100000);\n\tsceCommonDialogMsgDialogClose(&p);\n#endif\n\n\tEndPopup();\n\n\treturn 0;'),
    # 7. Popup
    ('#if defined(__SWITCH__)\n\t\tErrorApplicationConfig c;\n\t\terrorApplicationCreate(&c, "Fatal error", theString.c_str());\n\t\terrorApplicationShow(&c);\n#elif !defined(__EMSCRIPTEN__)',
     '#if defined(__SWITCH__)\n\t\tErrorApplicationConfig c;\n\t\terrorApplicationCreate(&c, "Fatal error", theString.c_str());\n\t\terrorApplicationShow(&c);\n#elif defined(__vita__)\n\t\tSceCommonDialogMsgDialogParam p;\n\t\tsceCommonDialogMsgDialogParamInit(&p);\n\t\tp.mode = SCE_MSG_DIALOG_MODE_ERROR_CODE;\n\t\tsceCommonDialogSetErrorMsgCode(&p, theString.c_str());\n\t\tsceCommonDialogMsgDialogShow(&p);\n\t\twhile (sceCommonDialogMsgDialogGetState(&p) != SCE_COMMON_DIALOG_STATE_FINISHED)\n\t\t\tsceKernelDelayThread(100000);\n\t\tsceCommonDialogMsgDialogClose(&p);\n#elif !defined(__EMSCRIPTEN__)'),
    # 8. SwitchScreenMode
    ('#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__)\n\t// Mobile/console platforms are always fullscreen; skip mode switching entirely.',
     '#if defined(__IPHONEOS__) || (defined(__ANDROID__) && !defined(__TERMUX__)) || defined(__SWITCH__) || defined(__vita__)\n\t// Mobile/console platforms are always fullscreen; skip mode switching entirely.'),
    # 9. app data folder
    ('#elif defined(__EMSCRIPTEN__)\n\t{\n\t\tSetAppDataFolder("/saves/");\n\t}\n#elif !defined(__SWITCH__)',
     '#elif defined(__EMSCRIPTEN__)\n\t{\n\t\tSetAppDataFolder("/saves/");\n\t}\n#elif defined(__vita__)\n\t{\n\t\tSetAppDataFolder("ux0:/data/PvZPortable/savedata/");\n\t}\n#elif !defined(__SWITCH__)'),
])

# ---------------- GLInterface.cpp ----------------
patch(B + '/graphics/GLInterface.cpp', [
    ('#ifdef __SWITCH__\n\tint width = 1280, height = 720;\n#else\n\tint width, height;\n\tSDL_GL_GetDrawableSize((SDL_Window*)mApp->mWindow, &width, &height);\n#endif',
     '#ifdef __SWITCH__\n\tint width = 1280, height = 720;\n#elif defined(__vita__)\n\tint width = 960, height = 544;\n#else\n\tint width, height;\n\tSDL_GL_GetDrawableSize((SDL_Window*)mApp->mWindow, &width, &height);\n#endif'),
    ('#ifdef __SWITCH__\n\teglSwapBuffers(mApp->mWindow, mApp->mSurface);\n#else\n\tSDL_GL_SwapWindow((SDL_Window*)mApp->mWindow);\n#endif',
     '#if defined(__SWITCH__) || defined(__vita__)\n\teglSwapBuffers(mApp->mWindow, mApp->mSurface);\n#else\n\tSDL_GL_SwapWindow((SDL_Window*)mApp->mWindow);\n#endif'),
])

# ---------------- main.cpp ----------------
# (no Vita-specific changes needed; vitaGL handles the splash internally)


# ---------------- CMakeLists.txt ----------------
patch('/home/x99/pvz-portable/CMakeLists.txt', [
    # platform sources
    ('elseif(EMSCRIPTEN)\n\t# libopenmpt has no Emscripten port; must be pre-built with emmake.',
     'elseif(VITA)\n\tlist(APPEND SOURCES\n\t\t${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/vita/Window.cpp\n\t\t${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/vita/Input.cpp\n\t)\n\tlist(APPEND PLAT_INCLUDES\n\t\t${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/vita\n\t)\nelseif(EMSCRIPTEN)\n\t# libopenmpt has no Emscripten port; must be pre-built with emmake.'),
    # SDL2::SDL2main is a dummy on Vita; vitaGL provides SDL_main via its SDL shim? No —
    # keep SDL2main (dummy main) and rely on vita-elf-create; nothing to change here.
])

print('ALL PATCHES APPLIED')
