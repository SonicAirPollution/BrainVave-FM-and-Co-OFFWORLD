/* SPDX-License-Identifier: MPL-2.0 */
#include "celestial.h"
static int sky_idx,sky_full,weather_idx;
static const char *const sky_kind_names[]={"MANUAL","MEASURED","MODEL","RADIUS","NO DATA","EEG BAND","EEG BAND"};
/* Color, level, noise LFO depth/rate/shape/target, noise ADSR,
   ocean bank, rain level/density/size/velocity/brightness/tilt,
   wind depth/rate/shape/direction, rain ADSR. Never changes beat/center. */
static const uint8_t weather_ctrl[]={COLOR,NOISE,DEPTH,RATE,SHAPE,DEST,TW_A,TW_D,TW_S,TW_R,NOISE_BANK,
 RAIN_VOL,RAIN_DENS,RAIN_SIZE,RAIN_VEL,RAIN_BRIGHT,RAIN_TILT,WIND_DEPTH,WIND_RATE,WIND_SHAPE,WIND_DIR,RAIN_A,RAIN_D,RAIN_S,RAIN_R};
typedef struct {const char *name;uint16_t v[25];} Weather;
static const Weather weather[]={
 {"Manual",{0}},
 {"Clear",{0,0,0,25,0,0,100,50,100,100,0,0,60,50,50,48,75,0,25,100,50,130,50,80,130}},
 {"Morning mist",{2,22,25,8,0,2,130,50,80,130,0,10,20,20,20,30,55,20,10,0,50,130,50,80,130}},
 {"Drizzle",{2,20,15,12,100,0,130,50,85,130,0,55,30,22,25,48,65,20,15,0,50,130,50,85,130}},
 {"Gentle rain",{2,30,20,15,0,0,130,50,100,130,0,68,61,45,46,48,74,25,15,100,50,130,50,90,130}},
 {"Downpour",{2,45,30,25,150,0,120,60,100,140,0,80,88,70,75,56,85,50,20,150,50,120,60,95,140}},
 {"Storm",{3,60,55,35,200,0,110,60,95,150,0,85,95,80,90,65,95,85,32,260,50,120,70,90,150}},
 {"Dry wind",{2,32,70,13,150,2,130,50,90,150,0,0,20,20,20,30,50,80,20,200,70,130,50,80,150}},
 {"Ocean drift",{2,45,85,9,0,0,150,50,100,150,1,18,26,50,40,30,60,22,8,0,50,150,50,90,150}},
 {"Breaking surf",{2,60,100,16,130,0,130,50,100,140,1,35,45,62,60,60,75,45,18,100,50,130,50,90,140}},
 {"Snow hush",{3,22,40,7,0,0,150,50,85,150,0,8,14,10,15,22,55,10,8,0,50,150,50,85,150}}
};
#define WX_N ((int)(sizeof(weather)/sizeof(weather[0])))
static int sky_playable(int i){return sky_catalog[i].kind!=SKY_NODATA;}
static int sky_apply(int i){
    sky_idx=i;
    const SkyPreset *s=&sky_catalog[i];
    if(s->kind==SKY_MANUAL||s->kind==SKY_NODATA)return 0;
    if(!recording&&ctrl[MODE]&&ctrl[MODE]!=5)ctrl[MODE]=0;
    int l=lane_for_ctrl(BEAT);lane_manual(l);ctrl[BEAT]=s->beat;lane_seed_preset(l,ctrl[BEAT]);
    return 1;
}
static int sky_scroll(int delta){
    int i=sky_idx,dir=delta<0?-1:1,steps=delta<0?-delta:delta;
    if(steps>SKY_N)steps=SKY_N;
    while(steps--){
        do{i+=dir;if(i<0)i=SKY_N-1;if(i>=SKY_N)i=0;}while(!sky_full&&!sky_playable(i));
    }
    return sky_apply(i);
}
static int sky_group(int dir){
    int i=sky_idx,original=sky_catalog[i].system;
    do{i+=dir;if(i<0)i=SKY_N-1;if(i>=SKY_N)i=0;}while(sky_catalog[i].system==original||(!sky_full&&!sky_playable(i)));
    /* Both directions land on the system's planet, not its final moon. */
    while(i>0&&sky_catalog[i-1].system==sky_catalog[i].system)i--;
    return sky_apply(i);
}
static void weather_apply(int i){
    weather_idx=i;
    if(!i)return;
    for(int j=0;j<25;j++){
        int k=weather_ctrl[j],l=lane_for_ctrl(k);lane_manual(l);ctrl[k]=twlim(weather[i].v[j],lower[k],upper[k]);lane_seed_preset(l,ctrl[k]);
    }
}
static const char *weather_label(void){
    if(!weather_idx)return "Manual";
    for(int j=0;j<25;j++)if(ctrl[weather_ctrl[j]]!=weather[weather_idx].v[j])return "Custom";
    return weather[weather_idx].name;
}
static int page_cycle(int p,int delta){
    static const uint8_t order[]={0,1,3,5,6,7,2,4};
    int j=0;while(j<7&&order[j]!=p)j++;
    j=(j+delta)%8;if(j<0)j+=8;return order[j];
}
