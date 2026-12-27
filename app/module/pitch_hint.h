/* SPDX-License-Identifier: MPL-2.0
 * UI-only A4=440 equal-temperament reference, including subaudio octaves.
 * Fixed-point normalization; no audio or parameter quantization. */
#pragma once
#include <stdint.h>
static int pitch_hint(uint32_t mhz,char *name,uint8_t *glow){
    static const uint32_t tones[13]={220000,233082,246942,261626,277183,293665,311127,329628,349228,369994,391995,415305,440000};
    static const uint32_t edges[12]={226446,239912,254178,269292,285305,302270,320244,339286,359461,380836,403482,427474};
    static const char letters[12]={'A','A','B','C','C','D','D','E','F','F','G','G'};
    static const uint16_t sharps=(1u<<1)|(1u<<4)|(1u<<6)|(1u<<9)|(1u<<11);
    if(!mhz){name[0]=0;*glow=0;return -200;}
    int oct=3,i=0;
    while(mhz<220000u){mhz*=2u;oct--;}
    while(mhz>=440000u){mhz=(mhz+1u)/2u;oct++;}
    while(i<12&&mhz>=edges[i])i++;
    uint32_t t=tones[i],d=mhz>t?mhz-t:t-mhz;
    uint32_t span=mhz>=t?(i<12?edges[i]-t:1u):(i? t-edges[i-1]:1u);
    uint32_t fade=d>=span?0u:255u-d*255u/span;
    *glow=(uint8_t)(72u+fade*183u/255u);
    int pc=i%12,o=oct+(i>=3),n=0;
    name[n++]=letters[pc];if(sharps&(1u<<pc))name[n++]='#';
    if(o<0){name[n++]='-';o=-o;}
    if(o>=10)name[n++]=(char)('0'+o/10);
    name[n++]=(char)('0'+o%10);name[n]=0;
    return (oct+1)*12+9+i; /* MIDI note number extended below zero */
}
static uint16_t pitch_ink(uint16_t bg,uint16_t fg,uint8_t g){
    uint32_t a=255u-g;
    return (uint16_t)((((bg>>11)*a+(fg>>11)*g+127u)/255u)<<11 |
        (((((bg>>5)&63u)*a+((fg>>5)&63u)*g+127u)/255u)<<5) |
        (((bg&31u)*a+(fg&31u)*g+127u)/255u));
}
