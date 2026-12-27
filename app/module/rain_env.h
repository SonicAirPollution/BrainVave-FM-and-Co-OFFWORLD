/* SPDX-License-Identifier: MPL-2.0. Independent rain ADSR. */
static volatile int rain_stage,rain_meter;
static struct {uint32_t trig,kill;int on,left,stage,sus;float value,end,inc;} reg;
static void rain_segment(int stage,float target,int samples){
    reg.stage=stage;reg.end=target;reg.left=samples;reg.inc=(target-reg.value)/(float)samples;
}
static void rain_gate(int on){
    int sustain=ctrl[RAIN_S];
    if(reg.kill!=tw_kill){reg.kill=tw_kill;rain_segment(TW_KILL,0,176);reg.on=0;}
    if(on&&(!reg.on||reg.trig!=tw_trig)){reg.trig=tw_trig;rain_segment(TW_ATTACK,1,441*twrate(ctrl[RAIN_A]));}
    else if(!on&&reg.on)rain_segment(TW_RELEASE,0,441*twrate(ctrl[RAIN_R]));
    else if(on&&(reg.stage==TW_HOLD||reg.stage==TW_DECAY)&&reg.sus!=sustain)rain_segment(TW_DECAY,sustain*.01f,441);
    reg.sus=sustain;reg.on=on;
}
static float rain_env_tick(void){
    if(reg.left>0){
        reg.value=reg.end-reg.inc*(reg.left-1);
        if(!--reg.left){
            reg.value=reg.end;
            if(reg.stage==TW_ATTACK)rain_segment(TW_DECAY,reg.sus*.01f,441*twrate(ctrl[RAIN_D]));
            else reg.stage=reg.stage==TW_DECAY?TW_HOLD:TW_IDLE;
        }
    }
    return reg.value<0?0:reg.value>1?1:reg.value;
}
