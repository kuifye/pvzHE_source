/* libvita2d's additive programs use ONE/ONE (premultiplied input), while our
 * PNGs and SDL renderer use straight RGBA. Fix only additive RGB at creation;
 * normal blending and all geometry stay unchanged. No SDK binary is modified. */
#ifdef PVZ_VITA_BUILD
#include <psp2/gxm.h>
int __real_sceGxmShaderPatcherCreateFragmentProgram(SceGxmShaderPatcher *,SceGxmShaderPatcherId,SceGxmOutputRegisterFormat,SceGxmMultisampleMode,const SceGxmBlendInfo *,const SceGxmProgram *,SceGxmFragmentProgram **);
int __wrap_sceGxmShaderPatcherCreateFragmentProgram(SceGxmShaderPatcher *p,SceGxmShaderPatcherId id,SceGxmOutputRegisterFormat format,SceGxmMultisampleMode msaa,const SceGxmBlendInfo *blend,const SceGxmProgram *vertex,SceGxmFragmentProgram **out){
 SceGxmBlendInfo corrected;
 if(blend && blend->colorFunc==SCE_GXM_BLEND_FUNC_ADD && blend->colorSrc==SCE_GXM_BLEND_FACTOR_ONE && blend->colorDst==SCE_GXM_BLEND_FACTOR_ONE){
  corrected=*blend;corrected.colorSrc=SCE_GXM_BLEND_FACTOR_SRC_ALPHA;blend=&corrected;
 }
 return __real_sceGxmShaderPatcherCreateFragmentProgram(p,id,format,msaa,blend,vertex,out);
}
#endif
