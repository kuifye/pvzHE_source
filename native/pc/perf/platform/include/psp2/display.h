#ifndef PSP2_DISPLAY_H
#define PSP2_DISPLAY_H

/* Vertical blank wait. On PC the SDL renderer already runs vsync, so this is
 * a no-op. */
void sceDisplayWaitVblankStart(void);

#endif /* PSP2_DISPLAY_H */
