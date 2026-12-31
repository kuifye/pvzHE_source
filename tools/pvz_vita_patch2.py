import re
p='/home/x99/pvz-portable/CMakeLists.txt'
raw=open(p,encoding='utf-8',newline='').read()
nl='\r\n' if '\r\n' in raw else '\n'
s=raw.replace('\r\n','\n')

def rep(old,new,tag):
    global s
    assert old in s, tag+' anchor missing'
    s=s.replace(old,new,1)

rep('else()\n\tif(VCPKG_TOOLCHAIN)\n\t\tfind_package(libopenmpt CONFIG REQUIRED)',
    'else()\n\tif(VITA)\n\t\t# libopenmpt has no Vita port; SDL-Mixer-X falls back to its\n\t\t# other music backends when it is absent.\n\t\tset(OPENMPT_LIB "")\n\telse()\n\tif(VCPKG_TOOLCHAIN)\n\t\tfind_package(libopenmpt CONFIG REQUIRED)',
    'patch1')

rep('\t\t\tendif()\n\t\tendif()\n\tendif()\n\tlist(APPEND SOURCES',
    '\t\t\tendif()\n\t\tendif()\n\tendif()\n\tendif()\n\tlist(APPEND SOURCES',
    'patch2')

# 3) Vita link libs: insert after the closing ) of the non-emscripten
# target_link_libraries block (the one containing Threads::Threads).
i=s.find('Threads::Threads')
assert i>0, 'patch3: Threads::Threads not found'
close=s.find('\n\t)', i)
assert close>0, 'patch3: closing paren not found'
close+=len('\n\t)')
addition=('\n\t\tif(VITA)\n'
 '\t\t\ttarget_link_libraries(pvz-portable PRIVATE\n'
 '\t\t\t\tvitaGL vitashark SceShaccCgExt mathneon\n'
 '\t\t\t\tSceGxm_stub SceDisplay_stub SceAppMgr_stub SceSysmodule_stub\n'
 '\t\t\t\tSceCtrl_stub SceTouch_stub SceCommonDialog_stub\n'
 '\t\t\t\tSceShaccCg_stub SceGpuEs4_stub\n'
 '\t\t\t\tSceAudio_stub SceAudioIn_stub SceMotion_stub SceHid_stub\n'
 '\t\t\t\tSceKernelDmacMgr_stub taihen_stub\n'
 '\t\t\t)\n'
 '\t\tendif()')
s=s[:close]+addition+s[close:]

open(p,'w',encoding='utf-8',newline='').write(s.replace('\n',nl))
print('PATCHED OK')
