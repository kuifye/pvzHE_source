import re
p='/home/x99/pvz-portable/CMakeLists.txt'
s=open(p,encoding='utf-8').read()

# 1) Vita: skip top-level libopenmpt requirement
old='''else()
\tif(VCPKG_TOOLCHAIN)
\t\tfind_package(libopenmpt CONFIG REQUIRED)'''
new='''else()
\tif(VITA)
\t\t# libopenmpt has no Vita port; SDL-Mixer-X falls back to its other
\t\t# music backends (or no MOD music) when it is absent.
\t\tset(OPENMPT_LIB "")
\telse()
\tif(VCPKG_TOOLCHAIN)
\t\tfind_package(libopenmpt CONFIG REQUIRED)'''
assert old in s, 'patch1 anchor missing'
s=s.replace(old,new,1)

# close the extra if(VITA)/else() block
old2='''\t\t\tendif()
\t\tendif()
\tendif()
\tlist(APPEND SOURCES
\t\t${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/default/Window.cpp'''
new2='''\t\t\tendif()
\t\tendif()
\tendif()
\tendif()
\tlist(APPEND SOURCES
\t\t${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/default/Window.cpp'''
assert old2 in s, 'patch2 anchor missing'
s=s.replace(old2,new2,1)

# 2) Vita link libs — locate the non-emscripten target_link_libraries block
m=re.search(r'else\(\n\ttarget_link_libraries\(pvz-portable PRIVATE\n((?:\t\t.*\n)+?)\t\)\n', s)
assert m, 'patch3 anchor missing'
block=m.group(1)
assert 'SDL2_mixer_ext_Static' in block and 'Threads::Threads' in block
addition='''\t\tif(VITA)
\t\t\ttarget_link_libraries(pvz-portable PRIVATE
\t\t\t\tvitaGL vitashark SceShaccCgExt mathneon
\t\t\t\tSceGxm_stub SceDisplay_stub SceAppMgr_stub SceSysmodule_stub
\t\t\t\tSceCtrl_stub SceTouch_stub SceCommonDialog_stub
\t\t\t\tSceShaccCg_stub SceGpuEs4_stub
\t\t\t\tSceAudio_stub SceAudioIn_stub SceMotion_stub SceHid_stub
\t\t\t\tSceKernelDmacMgr_stub taihen_stub
\t\t\t)
\t\tendif()
'''
s=s[:m.end(1)] + addition + s[m.end(1):]

open(p,'w',encoding='utf-8').write(s)
print('PATCHED OK')
