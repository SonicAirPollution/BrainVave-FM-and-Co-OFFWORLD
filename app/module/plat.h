/* SPDX-License-Identifier: MPL-2.0
 * BrainVave host adapter contract: the host owns all hardware access. */
#pragma once
#include <stdint.h>
#include <stddef.h>
void *memset(void *,int,size_t);
void *memcpy(void *,const void *,size_t);
int strcmp(const char *,const char *);
enum { B_FX,B_SEL,B_ENV,B_LFO,B_EDIT,B_GLO,B_HOME,B_SAVE,B_ARP,B_SEQ,B_PLAY,B_REC,B_OCTDN,B_OCTUP,NB };
enum { EN_SELECT,EN_ALGO,EN_PRESET,EN_K1,EN_K2,EN_K3,EN_K4,NE };
#define PLAT_WHITE_KEYS {0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26}
#define PLAT_BLACK_KEYS {1,3,5,8,10,13,15,17,20,22,25}
#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3)))
#ifndef PLAT_POOL
#define PLAT_POOL __attribute__((section(".pool")))
#endif
typedef struct {int id;} brainvave_font_t;
static const brainvave_font_t FONT_XS={0},FONT_S={1},FONT_B={2};
uint32_t plat_ms(void);
uint32_t plat_buttons(void);
uint32_t plat_keys(void);
int32_t plat_enc(int);
int plat_store_load(uint32_t,void*,uint32_t);
int plat_store_save(uint32_t,const void*,uint32_t);
void plat_leds(uint32_t,uint32_t);
void plat_lights(uint32_t,uint32_t,uint32_t,uint32_t,int);
void bv_cv_begin(uint32_t,uint32_t,uint16_t);
void bv_cv_rect(int32_t,int32_t,int32_t,int32_t,uint16_t);
void bv_cv_blit(uint32_t,uint32_t);
int32_t bv_cv_text(int32_t,int32_t,const brainvave_font_t*,const char*,uint16_t);
int32_t bv_text_w(const brainvave_font_t*,const char*);
#define cv_begin bv_cv_begin
#define cv_rect bv_cv_rect
#define cv_blit bv_cv_blit
#define cv_text bv_cv_text
#define text_w bv_text_w
