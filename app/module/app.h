/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "plat.h"
#define APP_NAME "BrainVave FM 1.3"
#define APP_BLOCK 256u
#define APP_SPLASH_RGB RGB(64,231,194)
enum {OBJ_TAKE,OBJ_PANEL,OBJ_LANES,OBJ_SYNTH_SEQ,OBJ_ENGINE_LFO,OBJ_NOBJ};
/* The host allocates persistent storage by logical object ID. */
void app_init(void);
void app_render(int32_t *,uint32_t,uint32_t);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *,const char *);
#define APP_HOST_EXPECT
int app_expect(const char *,int *);
#define APP_HOST_REBOOT
void app_host_reboot(void);
