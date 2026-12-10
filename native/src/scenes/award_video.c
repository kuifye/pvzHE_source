#include "award_video.h"
#ifdef PVZ_VITA_BUILD
#include "audio.h"
#include "animation_data_path.h"
#include <malloc.h>
#include <stdlib.h>
#include <vita2d.h>
#include <psp2/avplayer.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/sysmodule.h>

#define VIDEO_PATH "assets/game/video/adventure_finale.mp4"
#define VIDEO_BUFFERS 5
#define START_TIMEOUT 5.0f
#define FRAME_TIMEOUT 5.0f

static SceAvPlayerHandle player = -1;
static vita2d_texture frames[VIDEO_BUFFERS];
static int current = -1;
static int width, height;
static int loaded_module;
static float frame_age;
static char video_path[256];
static int audio_owned;

static void *decoder_alloc(void *unused, uint32_t alignment, uint32_t size) {
    (void)unused;
    if (alignment < sizeof(void *)) alignment = sizeof(void *);
    return memalign(alignment, size);
}

static void decoder_free(void *unused, void *ptr) {
    (void)unused;
    free(ptr);
}

static void *video_frame_alloc(void *unused, uint32_t alignment, uint32_t size) {
    (void)unused;
    const uint32_t page = 1024 * 1024;
    if (alignment > page || !size || size > UINT32_MAX - (page - 1)) return NULL;
    size = (size + page - 1) & ~(page - 1);
    SceUID uid = sceKernelAllocMemBlock("pvzh_finale_frame",
                                    SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW, size, NULL);
    if (uid < 0) return NULL;
    void *address = NULL;
    if (sceKernelGetMemBlockBase(uid, &address) < 0 ||
        sceGxmMapMemory(address, size, SCE_GXM_MEMORY_ATTRIB_RW) < 0) {
        sceKernelFreeMemBlock(uid);
        return NULL;
    }
    return address;
}

static void video_frame_free(void *unused, void *address) {
    (void)unused;
    if (!address) return;
    SceUID uid = sceKernelFindMemBlockByAddr(address, 0);
    sceGxmUnmapMemory(address);
    if (uid >= 0) sceKernelFreeMemBlock(uid);
}

int award_video_open(void) {
    if (player >= 0) return 1;
    if (!animation_data_path(video_path, sizeof(video_path), VIDEO_PATH)) return 0;
    if (!audio_bgm_preload("AdventureFinaleVideo")) return 0;
    audio_owned = 1;
    frame_age = 0.0f;
    return 1;
}

static int start_video_decoder(void) {
    if (!loaded_module) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_AVPLAYER) < 0) return 0;
        loaded_module = 1;
    }
    SceAvPlayerInitData config = {0};
    config.memoryReplacement.allocate = decoder_alloc;
    config.memoryReplacement.deallocate = decoder_free;
    config.memoryReplacement.allocateTexture = video_frame_alloc;
    config.memoryReplacement.deallocateTexture = video_frame_free;
    config.basePriority = 0xA0;
    config.numOutputVideoFrameBuffers = VIDEO_BUFFERS;
    config.autoStart = SCE_TRUE;
    player = sceAvPlayerInit(&config);
    if (player < 0 || sceAvPlayerAddSource(player, video_path) < 0) {
        award_video_close();
        return 0;
    }
    frame_age = 0.0f;
    return 1;
}

int award_video_update(float dt) {
    frame_age += dt;
    if (player < 0) {
        int ready = audio_bgm_preload_status();
        if (ready < 0 || frame_age >= START_TIMEOUT) return AWARD_VIDEO_FAILED;
        if (!ready) return AWARD_VIDEO_PLAYING;
        if (!start_video_decoder()) return AWARD_VIDEO_FAILED;
    }
    if (!sceAvPlayerIsActive(player)) {
        if (current >= 0) return AWARD_VIDEO_FINISHED;
        return frame_age >= START_TIMEOUT ? AWARD_VIDEO_FAILED : AWARD_VIDEO_PLAYING;
    }
    SceAvPlayerFrameInfo frame;
    if (sceAvPlayerGetVideoData(player, &frame) && frame.pData &&
        frame.details.video.width && frame.details.video.height) {
        int next = (current + 1) % VIDEO_BUFFERS;
        SceGxmTexture *texture = &frames[next].gxm_tex;
        int w = frame.details.video.width, h = frame.details.video.height;
        if (sceGxmTextureInitLinear(texture, frame.pData, SCE_GXM_TEXTURE_FORMAT_YVU420P2_CSC1,
                                    w, h, 0) >= 0) {
            sceGxmTextureSetMinFilter(texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmTextureSetMagFilter(texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
            if (current < 0) audio_bgm_start_preloaded();
            current = next;
            width = w;
            height = h;
            frame_age = 0.0f;
        }
    }
    return frame_age >= FRAME_TIMEOUT ? AWARD_VIDEO_FAILED : AWARD_VIDEO_PLAYING;
}

void award_video_draw(void) {
    vita2d_draw_rectangle(0, 0, 960, 544, RGBA8(0, 0, 0, 255));
    if (current < 0) return;
    float sx = 960.0f / width, sy = 544.0f / height;
    float scale = sx < sy ? sx : sy;
    vita2d_draw_texture_scale(&frames[current], (960.0f - width * scale) * 0.5f,
                              (544.0f - height * scale) * 0.5f, scale, scale);
}

void award_video_close(void) {
    if (audio_owned) {
        audio_bgm_stop_now();
        audio_owned = 0;
    }
    if (player >= 0) {
        /* Decoder owns the frame memory until submitted draws have retired. */
        vita2d_wait_rendering_done();
        sceAvPlayerStop(player);
        sceAvPlayerClose(player);
        player = -1;
    }
    current = -1;
    frame_age = 0.0f;
    if (loaded_module) {
        sceSysmoduleUnloadModule(SCE_SYSMODULE_AVPLAYER);
        loaded_module = 0;
    }
}
#else
int award_video_open(void) { return 0; }
int award_video_update(float dt) { (void)dt; return AWARD_VIDEO_FAILED; }
void award_video_draw(void) {}
void award_video_close(void) {}
#endif
