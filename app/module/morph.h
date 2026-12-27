/* SPDX-License-Identifier: MPL-2.0
 * Analytic wavetable frames. One shared rising zero crossing and
 * one phase accumulator. No interpolation across a discontinuity in time. */
static float tw_frame(int index,uint32_t ph){
    float p=(ph>>8)*(1.0f/16777216.0f);
    if(index==0)return fm_clampf(tw_sine(ph),-1.0f,1.0f);
    if(index==1)return p<0.25f?4*p:p<0.75f?2-4*p:4*p-4;
    if(index==2)return p<0.5f?2*p:2*p-2;
    return ph<0x80000000u?1.0f:-1.0f;
}
static float tw_wave(float x,uint32_t ph){
    if(x>=300.0f)return tw_frame(3,ph);
    int j=x>=200.0f?2:x>=100.0f?1:0;
    float f=(x-100.0f*j)*0.01f;
    float v=tw_frame(j,ph);
    return v+f*(tw_frame(j+1,ph)-v);
}
/* 30 ms linear interpolation from the instantaneous value, even
 * if a second encoder update arrives before the first ramp completes. */
static float tw_morph(int target){
    if(target!=dsp.goal){
        dsp.goal=target;
        dsp.remain=1323;
        dsp.delta=(target-dsp.pos)*(1.0f/1323.0f);
    }
    if(dsp.remain){
        dsp.pos+=dsp.delta;
        if(!--dsp.remain)dsp.pos=(float)dsp.goal;
    }
    return dsp.pos;
}
