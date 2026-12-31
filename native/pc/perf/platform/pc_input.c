/* PC input layer: keyboard + mouse + optional gamepad, feeding the same
 * InputState the game already consumes. Replaces the Vita input.c. */

#include "input.h"   /* original header: declares InputState inp; includes <psp2/ctrl.h> */
#include "pc_path.h"
#include "psp2/kernel/processmgr.h"

/* MinGW's <intrin.h> (pulled in by SDL) declares a function `inp` that
 * collides with the game's global `InputState inp`; rename it only while the
 * SDL headers are being parsed. */
#define inp __sdl_intrin_inp
#define inp pc_unused_port_inp
#include <SDL2/SDL.h>
#undef inp
#undef inp
#include <string.h>
#include <math.h>

InputState inp;

static unsigned int s_old = 0;
static int   s_repeat_btn = 0;
static float s_repeat_t = 0;
static float s_last_cycle = -1.0f;
static int   s_touch_was_down = 0;
static int   s_face_swap;
void input_set_face_swap(int enabled) { s_face_swap = enabled ? 1 : 0; }
static unsigned int face_swap_mask(unsigned int m) {
    unsigned int f = m & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE);
    return (m & ~(SCE_CTRL_CROSS | SCE_CTRL_CIRCLE)) |
           ((f & SCE_CTRL_CROSS) ? SCE_CTRL_CIRCLE : 0u) |
           ((f & SCE_CTRL_CIRCLE) ? SCE_CTRL_CROSS : 0u);
}
static int   g_lx = 128, g_ly = 128;
static SDL_GameController *s_pad = NULL;

void input_init(void) {
    memset(&inp, 0, sizeof(inp));
    s_old = 0; s_repeat_btn = 0; s_repeat_t = 0; s_last_cycle = -1.0f;
    s_touch_was_down = 0; g_lx = 128; g_ly = 128;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            s_pad = SDL_GameControllerOpen(i);
            if (s_pad) break;
        }
    }
    /* v228：打开 SDL 文本输入，玩家名字编辑框就能直接接物理键盘，
     * 不必只用屏幕软键盘。全局开着没有副作用 —— 只有 scene_profiles.c
     * 的编辑态会消费 inp.text，其余场景完全忽略这个通道。 */
    SDL_StartTextInput();
}

/* ---- keyboard -> Vita button bits ---- */
static unsigned int kb_mask(const Uint8 *k) {
    unsigned int m = 0;
    if (k[SDL_SCANCODE_UP])    m |= SCE_CTRL_UP;
    if (k[SDL_SCANCODE_DOWN])  m |= SCE_CTRL_DOWN;
    if (k[SDL_SCANCODE_LEFT])  m |= SCE_CTRL_LEFT;
    if (k[SDL_SCANCODE_RIGHT]) m |= SCE_CTRL_RIGHT;
    if (k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_SPACE])       m |= SCE_CTRL_CROSS;
    if (k[SDL_SCANCODE_X] || k[SDL_SCANCODE_ESCAPE])     m |= SCE_CTRL_CIRCLE;
    if (k[SDL_SCANCODE_A])     m |= SCE_CTRL_TRIANGLE;
    if (k[SDL_SCANCODE_S])     m |= SCE_CTRL_SQUARE;
    if (k[SDL_SCANCODE_Q])     m |= SCE_CTRL_L;
    if (k[SDL_SCANCODE_W])     m |= SCE_CTRL_R;
    if (k[SDL_SCANCODE_RETURN]) m |= SCE_CTRL_START;
    if (k[SDL_SCANCODE_TAB])   m |= SCE_CTRL_SELECT;
    if (k[SDL_SCANCODE_LSHIFT]) m |= SCE_CTRL_L2;
    if (k[SDL_SCANCODE_RSHIFT]) m |= SCE_CTRL_R2;
    return m;
}

static unsigned int pad_mask(void) {
    unsigned int m = 0;
    if (!s_pad) return m;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_UP))    m |= SCE_CTRL_UP;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN))  m |= SCE_CTRL_DOWN;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT))  m |= SCE_CTRL_LEFT;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) m |= SCE_CTRL_RIGHT;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_A)) m |= SCE_CTRL_CROSS;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_B)) m |= SCE_CTRL_CIRCLE;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_X)) m |= SCE_CTRL_SQUARE;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_Y)) m |= SCE_CTRL_TRIANGLE;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))  m |= SCE_CTRL_L;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) m |= SCE_CTRL_R;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_LEFTSTICK))  m |= SCE_CTRL_L2;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) m |= SCE_CTRL_R2;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_START)) m |= SCE_CTRL_START;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_BACK))  m |= SCE_CTRL_SELECT;
    return m;
}

void input_update(float dt) {
    /* Pump the SDL/Win32 message queue every frame. Without this the window is
     * never serviced and Windows marks the app "Not Responding" (frozen, clicks
     * ignored). It also refreshes the keyboard/mouse state that
     * SDL_GetKeyboardState / SDL_GetMouseState read below, and lets us exit
     * cleanly when the window is closed. */
    /* v228：物理键盘直输。字段是「本帧」语义，先清零，事件循环里再填。
     * 只收 ASCII 32..126（与 profile.c::valid_name 一致）：中文输入法的
     * UTF-8 字节 >= 128 会被丢掉，避免写出一个字体显示不出来的名字。 */
    inp.text_len = 0; inp.text[0] = 0;
    inp.key_backspace = inp.key_submit = inp.key_cancel = 0;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) sceKernelExitProcess(0);
        else if (ev.type == SDL_TEXTINPUT) {
            for (const char *p = ev.text.text; *p; ++p) {
                unsigned char c = (unsigned char)*p;
                if (c < 32 || c > 126) continue;
                if (inp.text_len + 1 >= (int)sizeof(inp.text)) break;
                inp.text[inp.text_len++] = (char)c;
            }
            inp.text[inp.text_len] = 0;
        } else if (ev.type == SDL_KEYDOWN) {
            if (ev.key.keysym.sym == SDLK_BACKSPACE) inp.key_backspace = 1;
            else if (ev.key.keysym.sym == SDLK_RETURN ||
                     ev.key.keysym.sym == SDLK_KP_ENTER) inp.key_submit = 1;
            else if (ev.key.keysym.sym == SDLK_ESCAPE) inp.key_cancel = 1;
        }
    }

    const Uint8 *k = SDL_GetKeyboardState(NULL);
    unsigned int mask = kb_mask(k) | pad_mask();
    if (s_face_swap) mask = face_swap_mask(mask);

    if (s_pad) {
        Sint16 ax = SDL_GameControllerGetAxis(s_pad, SDL_CONTROLLER_AXIS_LEFTX);
        Sint16 ay = SDL_GameControllerGetAxis(s_pad, SDL_CONTROLLER_AXIS_LEFTY);
        g_lx = ax < 0 ? 0 : (ax > 0 ? 255 : 128);
        g_ly = ay < 0 ? 0 : (ay > 0 ? 255 : 128);
    } else {
        g_lx = (mask & SCE_CTRL_LEFT)  ? 0   : ((mask & SCE_CTRL_RIGHT) ? 255 : 128);
        g_ly = (mask & SCE_CTRL_UP)    ? 0   : ((mask & SCE_CTRL_DOWN)  ? 255 : 128);
    }

    inp.held    = mask;
    inp.pressed = mask & ~s_old;
    inp.released = ~mask & s_old;
    s_old = mask;

    /* long-press auto-repeat (mirrors original input.c behaviour) */
    if (inp.pressed) {
        s_repeat_btn = (int)inp.pressed; s_repeat_t = 0; s_last_cycle = -1.0f;
    } else if (inp.held && (unsigned int)s_repeat_btn == inp.held) {
        s_repeat_t += dt;
        if (s_repeat_t >= 0.30f) {
            float cyc = s_repeat_t - 0.30f;
            if (s_last_cycle < 0 || cyc - s_last_cycle >= 0.09f) {
                s_last_cycle = cyc; inp.pressed |= inp.held;
            }
        }
    } else if (!inp.held) {
        s_repeat_btn = 0; s_repeat_t = 0;
    }

    /* mouse acts as the touchscreen (logical 960x544 coordinates) */
    int mx, my; Uint32 mb = SDL_GetMouseState(&mx, &my);
    int win_w, win_h; pc_window_size(&win_w, &win_h);
    float gx = win_w ? (float)mx / (float)win_w * 960.0f : 0.0f;
    float gy = win_h ? (float)my / (float)win_h * 544.0f : 0.0f;

    /* v134：鼠标位置不依赖按键状态，未按下时也要实时暴露给渲染层画种植影子。 */
    inp.pointer_x = (int)gx;
    inp.pointer_y = (int)gy;
    inp.pointer_valid = 1;

    inp.tap = 0; inp.tap_released = 0;
    if (mb & SDL_BUTTON_LMASK) {
        inp.touch_down = 1; inp.touch_x = (int)gx; inp.touch_y = (int)gy;
        if (!s_touch_was_down) { inp.tap = 1; inp.tap_x = inp.touch_x; inp.tap_y = inp.touch_y; }
        s_touch_was_down = 1;
    } else {
        /* v134：抬起坐标用本帧真实鼠标位置，不再沿用上一帧的 touch_x/y ——
         * 拖放到边缘时旧写法会把落点算到前一帧那一格。 */
        if (s_touch_was_down) { inp.tap_released = 1; inp.rel_x = (int)gx; inp.rel_y = (int)gy; }
        inp.touch_down = 0; s_touch_was_down = 0;
    }
}

/* v229：PC 没有 SceImeDialog（Vita 专有），给出恒空桩。
 * ime_poll() 固定返回 -2，scene_profiles.c 的编辑态因此自动落到
 * 「SDL 物理键盘直输 + 自绘软键盘」那条分支，行为与 v228 完全一致。 */
int  ime_active(void) { return 0; }
int  ime_open(const char *title, const char *initial, int cap) {
    (void)title; (void)initial; (void)cap; return 0;
}
int  ime_poll(char *out, int cap) { (void)out; (void)cap; return -2; }
void ime_abort(void) { }

int input_repeat(unsigned int mask) { return (inp.pressed & mask) != 0; }

float input_axis_x(void) {
    float v = ((float)g_lx - 128.0f) / 128.0f;
    if (fabsf(v) < 0.35f) return 0.0f;
    return v < 0 ? -1.0f : 1.0f;
}
float input_axis_y(void) {
    float v = ((float)g_ly - 128.0f) / 128.0f;
    if (fabsf(v) < 0.35f) return 0.0f;
    return v < 0 ? -1.0f : 1.0f;
}
