/* Ghost Beat on the FM-1: the app's half of fm1-base's contract */
#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "GHOST BEAT"
#define APP_TOUCH                        /* the keys' velocity (fm1-base's lib/touch.h) */
#define APP_SPLASH
void app_splash(void);
#define APP_SPLASH_RGB RGB(130, 220, 255)
#define APP_CANVAS_PX (240u * 24u)       /* the platform's own screens (update, crash), a strip at a time */
#define APP_BLOCK 256u
/* the platform's panel calibration stays where every firmware keeps it. Object 0 is never written: its place is where
 * h1 and OM-1 keep their settings. Ghost Beat's patterns are elsewhere (app.c): OM-1 and OM-2 find everything again after it */
enum { OBJ_NONE, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
