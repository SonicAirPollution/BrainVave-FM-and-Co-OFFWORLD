/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"
#include "app.c"
void tw_background(void){tw_move(plat_ms());}
int tw_bus_active(void){return running||dsp.gate>0.00001f||eg.stage!=TW_IDLE||reg.stage!=TW_IDLE||rain.mix>0.00001f;}
void tw_force_home(void){enc_reset();page=0;last_draw=0;last_btn=0;lane_last_keys=0;}
void tw_sync_input(void){enc_reset();last_btn=plat_buttons();lane_last_keys=plat_keys();last_draw=0;}
void tw_draw_only(void){uint32_t now=plat_ms();if(now-last_draw>=48){last_draw=now;tw_draw();}}

/* Pitch class glow for the four stereo oscillator readouts. Low
 * modulation rates are included only when their layer is enabled.
 * Same exact mathematical reference as the BrainVave panel. */
static void tw_pitch_add(uint8_t *level,uint32_t mhz){
    char label[8];uint8_t glow;
    int n=pitch_hint(mhz,label,&glow);
    if(!glow)return;
    n=(n%12+12)%12;
    if(level[n]<glow)level[n]=glow;
}
void tw_pitch_levels(uint8_t level[12]){
    memset(level,0,12);
    int c=ctrl[CENTER],b=ctrl[BEAT];
    tw_pitch_add(level,10u*c);
    tw_pitch_add(level,10u*b);
    tw_pitch_add(level,10*c-5*b);
    tw_pitch_add(level,10*c+5*b);
    if(ctrl[COLOR]&&ctrl[NOISE]&&ctrl[DEPTH])tw_pitch_add(level,10u*twrate(ctrl[RATE]));
    if(ctrl[RAIN_VOL]&&ctrl[WIND_DEPTH])tw_pitch_add(level,10u*twrate(ctrl[WIND_RATE]));
}

/* Never replace automation step/bank lamps with a pitch guide. */
int tw_pitch_keys_allowed(void){return page!=4;}

/* Current automation/reference; audio routing is unchanged. */
void tw_pull_reference(int *beat,int *center,int *amount){
    *beat=running?ctrl[BEAT]:0;
    *center=running?ctrl[CENTER]:0;
    *amount=tw_harmony_pull;
}

void bv_reference(float *center,float *beat,int *amount){
    *center=running?dsp.c:0.f;
    *beat=running?dsp.b:0.f;
    *amount=tw_harmony_pull;
}
