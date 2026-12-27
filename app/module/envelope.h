/* SPDX-License-Identifier: MPL-2.0
 * Audio-thread ADSR. Each segment starts at the current gain. */
enum {TW_IDLE,TW_ATTACK,TW_DECAY,TW_HOLD,TW_RELEASE,TW_KILL};
static volatile int tw_stage,tw_meter;
static volatile uint32_t tw_trig,tw_kill;
static struct {
    uint32_t trig,kill;
    int on,left,stage,sus;
    float value,end,inc;
} eg;
static void tw_segment(int stage,float target,int samples){
    eg.stage=stage;eg.end=target;eg.left=samples;
    eg.inc=(target-eg.value)/(float)samples;
}
static void tw_gate(int on){
    int sustain=ctrl[TW_S];
    if(eg.kill!=tw_kill){
        eg.kill=tw_kill;
        tw_segment(TW_KILL,0,176);
        eg.on=0;
    }
    if(on && (!eg.on || eg.trig!=tw_trig)){
        eg.trig=tw_trig;
        tw_segment(TW_ATTACK,1,441*twrate(ctrl[TW_A]));
    }else if(!on && eg.on){
        tw_segment(TW_RELEASE,0,441*twrate(ctrl[TW_R]));
    }else if(on && (eg.stage==TW_HOLD || eg.stage==TW_DECAY) && eg.sus!=sustain){
        tw_segment(TW_DECAY,0.01f*sustain,441);
    }
    eg.sus=sustain;eg.on=on;
}
static float tw_env_tick(void){
    if(eg.left>0){
        eg.value=eg.end-eg.inc*(eg.left-1);
        if(--eg.left==0){
            eg.value=eg.end;
            if(eg.stage==TW_ATTACK)tw_segment(TW_DECAY,eg.sus*0.01f,441*twrate(ctrl[TW_D]));
            else eg.stage=eg.stage==TW_DECAY?TW_HOLD:TW_IDLE;
        }
    }
    return fm_clampf(eg.value,0,1);
}
