/* SPDX-License-Identifier: MPL-2.0
 * Braintrain Resonance 0.5. Noise colour filters adapted from Braintrain FM 0.3. */
#include "fastmath.h"
#define TW_MAGIC 0x54573101u
#define TW_CAP 600
typedef struct {uint16_t ms,c,b;} Knot;
typedef struct {uint32_t magic,count;Knot p[TW_CAP];} Take;
static Take take;
enum {CENTER,BEAT,COLOR,NOISE,DEPTH,RATE,SHAPE,DEST,MODE,REPEAT,LEFTVOL,RIGHTVOL,TW_A,TW_D,TW_S,TW_R,RAIN_VOL,RAIN_DENS,RAIN_SIZE,RAIN_VEL,RAIN_BRIGHT,RAIN_TILT,WIND_DEPTH,WIND_RATE,WIND_SHAPE,WIND_DIR,RAIN_A,RAIN_D,RAIN_S,RAIN_R,NOISE_BANK};
static const int lower[31]={6000,0,0,0,0,1,0,0,0,0,0,0,1,1,0,1,0,0,0,0,0,0,0,1,0,0,1,1,0,1,0};
static const int upper[31]={60000,8000,3,100,100,190,300,3,5,1,100,100,190,190,100,190,100,100,100,100,100,100,100,190,300,100,190,190,100,190,1};
static volatile int ctrl[31];
static volatile int running;
static volatile int tw_harmony_pull=35;
static uint32_t last_draw;
static int page,recording,dirty,tw_idx,save_pending;
static uint32_t start_ms,last_btn,elapsed,stop_ms,last_turn[2],msg_until;
static const char *msg;
static const char *const modes[]={"Manual","My take","Steady","Beat arc","C arc","Lanes"};
static const char *const colors[]={"Off","White","Pink","Brown"};
static const char *const shapes[]={"Sine","Triangle","Saw","Square"};
static const char *const targets[]={"Level","Pan","Filter","Width"};
static int twrate(int v){return v<=100?v:100+10*(v-100);}
static int twlim(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
/* Acceleration is based on physical encoder timing and direction. An
 * idle pause, reversal or page change immediately restores precision.
 * Discrete choices deliberately skip this scaling. */
static uint32_t enc_time[NE];
static int8_t enc_dir[NE];
static uint8_t enc_tiers[NE];
static void enc_reset(void){memset(enc_time,0,sizeof enc_time);memset(enc_dir,0,sizeof enc_dir);memset(enc_tiers,0,sizeof enc_tiers);}
static int enc_tier(int role,int delta,uint32_t now){
    if(!delta)return 0;
    int sign=delta>0?1:-1,tier=0;
    uint32_t dt=now-enc_time[role];
    if(enc_dir[role]==sign){
        if(!dt)tier=enc_tiers[role]; /* multiple detents in one poll */
        else if(dt<45)tier=3;
        else if(dt<90)tier=2;
        else if(dt<160)tier=1;
    }
    enc_time[role]=now;enc_dir[role]=(int8_t)sign;enc_tiers[role]=(uint8_t)tier;
    return tier;
}
static int tw_param_delta(int k,int role,int e,uint32_t now){
    static const int general[]={1,2,5,10},carrier[]={1,10,100,500},beat[]={1,5,10,50};
    if(!e)return 0;
    if(k==COLOR||k==DEST||k==MODE||k==REPEAT||k==NOISE_BANK)return e;
    int t=enc_tier(role,e,now);
    int mul=k==CENTER?carrier[t]:k==BEAT?beat[t]:general[t];
    return e*mul;
}
static void note_tw(const char *s){msg=s;msg_until=plat_ms()+1500;}
typedef struct { uint32_t seed; float low,mid,high,brown,lp; } air_filter;
static air_filter air_fl[2]={{0x23456789u},{0x97eab43du}};
static float air_noise_sample(air_filter *s,float white,float pink,float brown,float alpha){
    uint32_t u=s->seed;
    u^=u<<13;u^=u>>17;u^=u<<5;s->seed=u;
    float x=(float)((int32_t)(u>>8)-8388608)*(1.0f/8388608.0f);
    s->low=0.99765f*s->low+0.099046f*x;
    s->mid=0.963f*s->mid+0.2965164f*x;
    s->high=0.57f*s->high+1.0526913f*x;
    s->brown=0.996f*s->brown+0.084f*x;
    float y=x*white+0.34f*pink*(s->low+s->mid+s->high+0.1848f*x)+brown*s->brown;
    s->lp+=alpha*(y-s->lp);
    return s->lp;
}

static struct {
    uint32_t pl,pr,ph;
    int goal,remain; float pos,delta;
    float c,b,gate,l,r,gain,col[3],volume,mod[4],bank_mix;
} dsp;
/* Read-only audio telemetry for the panel. Published once per block,
 * never used by the synthesis path. A sequence counter rejects torn snapshots. */
typedef struct {
    uint32_t pl,pr,ph;
    float c,b,gate,l,r,noise,env,shape,depth,mod[4];
    int kind,dest;
    uint32_t hits[2],wind_phase;float wind,wind_shape,rain_env,rain_mix,rain_drift,noise_bank_mix;
} TwVisual;
static volatile uint32_t vis_seq;
static volatile TwVisual vis_audio;
static float tw_sine(uint32_t p){return fm_sinf((float)(p>>8)*(6.283185307f/16777216.0f));}
#include "morph.h"
#include "ocean.h"
#include "envelope.h"
#include "rain_env.h"
#include "rain.h"
static void vis_publish(int kind,int dest,float depth){
    vis_seq++;
    vis_audio.pl=dsp.pl;vis_audio.pr=dsp.pr;vis_audio.ph=dsp.ph;
    vis_audio.c=dsp.c;vis_audio.b=dsp.b;
    vis_audio.gate=dsp.gate;vis_audio.l=dsp.l;vis_audio.r=dsp.r;
    vis_audio.noise=dsp.volume;vis_audio.env=eg.value;
    vis_audio.shape=dsp.pos;vis_audio.depth=depth;
    for(int j=0;j<4;j++)vis_audio.mod[j]=dsp.mod[j];
    vis_audio.kind=kind;vis_audio.dest=dest;vis_audio.noise_bank_mix=dsp.bank_mix;
    vis_audio.hits[0]=rain.hit_total[0];vis_audio.hits[1]=rain.hit_total[1];
    vis_audio.wind_phase=rain.wind_phase;vis_audio.wind=rain.wind;vis_audio.wind_shape=rain.wind_shape;vis_audio.rain_drift=rain.drift;vis_audio.rain_env=reg.value;vis_audio.rain_mix=rain.mix;
    vis_seq++;
}

#include "lanes.h"
#include "dashboard.h"
void app_render(int32_t *out,uint32_t n,uint32_t master){
    const float unit=4294967296.0f/44100.0f;
    float tc=ctrl[CENTER]*0.01f,tb=ctrl[BEAT]*0.01f;
    int on=running,kind=ctrl[COLOR],shape=ctrl[SHAPE],dst=ctrl[DEST];
    float level=ctrl[NOISE]*0.0022f,dep=ctrl[DEPTH]*0.01f;
    uint32_t step=(uint32_t)(twrate(ctrl[RATE])*0.01f*unit);
    float gain=(master>4096?4096:master)*(8300000.0f/4096.0f);
    float left=ctrl[LEFTVOL]*0.0025f,right=ctrl[RIGHTVOL]*0.0025f;
    tw_gate(on);
    float rain_level=ctrl[RAIN_VOL]*.01f;
    uint32_t wind_step=(uint32_t)(twrate(ctrl[WIND_RATE])*.01f*unit);
    rain_gate(on&&rain_level>0);
    if(dsp.gate==0){dsp.c=tc;dsp.b=tb;}
    float dc=(tc-dsp.c)/(700.0f+n),db=(tb-dsp.b)/(700.0f+n);
    float c=dsp.c,b=dsp.b;
    for(uint32_t i=0;i<n;i++){
        c+=dc;b+=db;
        dsp.pl+=(uint32_t)((c-0.5f*b)*unit);
        dsp.pr+=(uint32_t)((c+0.5f*b)*unit);
        if(eg.stage==TW_KILL){
            dsp.gate=dsp.gate>0.0057f?dsp.gate-0.0057f:0;
        }else dsp.gate+=(on-dsp.gate)*0.0015f;
        if(!on && dsp.gate<0.00001f)dsp.gate=0;
        dsp.gain+=(gain-dsp.gain)*0.003f;
        dsp.l+=(left-dsp.l)*0.002f;dsp.r+=(right-dsp.r)*0.002f;
        float l=tw_sine(dsp.pl)*dsp.l,r=tw_sine(dsp.pr)*dsp.r;
        l*=dsp.gate;r*=dsp.gate;
        float envelope=tw_env_tick();
        if(on || envelope>0)dsp.ph+=step;
        dsp.bank_mix+=(ctrl[NOISE_BANK]-dsp.bank_mix)*.002f;
        if(!ctrl[NOISE_BANK]&&dsp.bank_mix<.00001f)dsp.bank_mix=0;
        float morph=tw_morph(shape);
        float w=noise_wave(morph,dsp.ph,dsp.bank_mix);
        for(int j=0;j<4;j++){
            float v=dst==j?dep*(j==1?w:(1+w)*0.5f):0;
            dsp.mod[j]+=(v-dsp.mod[j])*0.005f;
        }
        for(int j=0;j<3;j++)dsp.col[j]+=((kind==j+1)-dsp.col[j])*0.002f;
        dsp.volume+=((kind?level:0)-dsp.volume)*0.002f;
        if(dsp.volume>0.000001f){
            float a=1-0.98f*dsp.mod[2],pan=dsp.mod[1];
            float x=air_noise_sample(air_fl,dsp.col[0],dsp.col[1],dsp.col[2],a);
            float y=air_noise_sample(air_fl+1,dsp.col[0],dsp.col[1],dsp.col[2],a);
            float m=(x+y)*0.5f,s=(x-y)*0.5f*(1-dsp.mod[3]);
            float v=envelope*dsp.volume*(1-dsp.mod[0]);
            l+=fm_clampf(m+s,-1,1)*v*(pan>0?1-pan:1);
            r+=fm_clampf(m-s,-1,1)*v*(pan<0?1+pan:1);
        }
        float re=rain_env_tick();
        float target=reg.stage!=TW_IDLE?rain_level:0.0f;
        rain.mix+=(target-rain.mix)*.002f;
        if(target==0&&rain.mix<.00001f)rain.mix=0;
        if(rain.mix>0&&re>0){
            float rx=0,ry=0;
            rain_tick(wind_step,&rx,&ry);
            float rg=rain.mix*re*.16f;
            l+=rx*rg;r+=ry*rg;
        }
        out[i*2]=(int32_t)(l*dsp.gain);
        out[i*2+1]=(int32_t)(r*dsp.gain);
    }
    tw_stage=eg.stage;tw_meter=(int)(eg.value*100.0f+0.5f);
    if(reg.stage==TW_IDLE&&rain.mix==0){
        for(int j=0;j<12;j++)rain.voices[j].remaining=0;
        rain.lp_l=rain.lp_r=0;
    }
    rain_stage=reg.stage;rain_meter=(int)(reg.value*100.0f+0.5f);
    dsp.c+=dc*n;dsp.b+=db*n;
    vis_publish(kind,dst,dep);
}
static void tw_store_point(uint32_t t){
    if(take.count && t<=take.p[take.count-1].ms)take.count--;
    if(take.count<TW_CAP)take.p[take.count++]=(Knot){(uint16_t)t,(uint16_t)ctrl[CENTER],(uint16_t)ctrl[BEAT]};
}
static void tw_stop(uint32_t now){
    if(recording==2){
        lane_capture(now-start_ms);
        recording=0;lane_arm=0;lane_dirty=1;
    }else if(recording==1){
        uint32_t t=now-start_ms;
        if(t<1)t=1;
        tw_store_point(t>60000?60000:t);
        recording=0;ctrl[MODE]=1;dirty=1;
    }
    running=0;stop_ms=now;
}
static void tw_start(uint32_t now,int rec){
    msg=0;
    lane_override=0;
    if(rec==2){
        lane_arm=lane_all?LANE_ALL:1u<<lane_sel;
        lanes.enabled|=lane_arm;lane_capture_reset();
        ctrl[MODE]=5;lane_capture(0);
    }else if(rec==1){
        memset(&take,0,sizeof take);take.magic=TW_MAGIC;
        ctrl[MODE]=0;tw_store_point(0);dirty=1;
    }else if(ctrl[MODE]==1 && !take.count){note_tw("No take - press REC");return;}
    recording=rec;elapsed=0;start_ms=now;tw_idx=0;tw_trig++;running=1;
}
static void tw_move(uint32_t now){
    if(!running)return;
    elapsed=now-start_ms;
    if(recording==2){
        lane_apply(elapsed,lane_arm|lane_override);
        lane_capture(elapsed);
        if(elapsed>=lane_duration()){tw_stop(now);note_tw("Lanes captured");}
        return;
    }
    if(recording==1){
        if(elapsed>=60000 || take.count>=TW_CAP-1){tw_stop(now);note_tw("Take full");}
        return;
    }
    int mode=ctrl[MODE];
    if(!mode)return;
    uint32_t dur=mode==5?lane_duration():mode==1?take.p[take.count-1].ms:60000;
    if(elapsed>=dur){
        if(ctrl[REPEAT]){elapsed%=dur;start_ms=now-elapsed;tw_idx=0;}
        else{elapsed=dur;tw_stop(now);}
    }
    if(mode==5){lane_apply(elapsed,lane_override);return;}
    if(mode==1){
        /* Replay knob targets at their recorded times. Both paths use
         * exactly the same continuous-phase pitch slew in app_render. */
        while(tw_idx+1<(int)take.count && elapsed>=take.p[tw_idx+1].ms)tw_idx++;
        ctrl[CENTER]=take.p[tw_idx].c;ctrl[BEAT]=take.p[tw_idx].b;
    }else{
        int pos=elapsed<30000?(int)elapsed:60000-(int)elapsed;
        ctrl[CENTER]=mode==4?12000+pos*20000/30000:20000;
        ctrl[BEAT]=mode==3?400+pos*600/30000:mode==4?600:783;
    }
}
static void tw_input(void){
    uint32_t now=plat_ms(),buttons=plat_buttons(),down=buttons&~last_btn;
    last_btn=buttons;
    uint32_t keys=plat_keys(),keydown=keys&~lane_last_keys;lane_last_keys=keys;
    if(down&(1u<<B_FX)){
        tw_stop(now);tw_kill++;note_tw("Muted");return;
    }
    if(save_pending && now-stop_ms>=200 && !tw_stage && !rain_stage){
        int pattern=save_pending==2;
        int ok=pattern?lane_save()==0:plat_store_save(OBJ_TAKE,&take,sizeof take)==0;
        if(ok){if(pattern)lane_dirty=0;else dirty=0;}
        note_tw(ok?(pattern?"Lanes saved":"Take saved"):"Save failed");save_pending=0;
    }
    if(save_pending)return;
    tw_move(now);
    int previous_page=page;
    if(down&(1u<<B_HOME))page=0;
    if(down&(1u<<B_ENV))page=page==7?5:(page==5||page==6)?7:page==3?0:3;
    if(down&(1u<<B_LFO))page=page==6?5:(page==5||page==7)?6:page==1?0:1;
    if((down&(1u<<B_ARP))&&page!=4)page=(page>=5)?0:5;
    if(down&(1u<<B_SEQ))page=page==2?0:2;
    if(down&(1u<<B_EDIT)){page=page==4?0:4;if(page==4&&!running)ctrl[MODE]=5;}
    int nav=plat_enc(EN_SELECT);
    if(nav){page=page_cycle(page,nav);if(page==4&&!running)ctrl[MODE]=5;}
    if(page!=previous_page)enc_reset();
    if(down&(1u<<B_PLAY)){if(running)tw_stop(now);else{if(page==4)ctrl[MODE]=5;tw_start(now,0);}}
    if(down&(1u<<B_REC)){
        if(recording)tw_stop(now);
        else tw_start(now,(page>=4||ctrl[MODE]==5)?2:1);
    }
    if(down&(1u<<B_SAVE)){
        if(running)note_tw("Stop before saving");
        else if(tw_stage==TW_RELEASE||rain_stage==TW_RELEASE)note_tw("Wait for tail or FX");
        else if(page==4||ctrl[MODE]==5)save_pending=2;
        else if(!take.count)note_tw("Record a take first");
        else save_pending=1;
    }
    if(page==4){lane_edit(down,buttons,keys,keydown,now);tw_move(now);return;}
    lane_hold=0;lane_sel_held=lane_sel_used=0;
    if(page>=5){
        int first=page==5?RAIN_VOL:page==6?WIND_DEPTH:RAIN_A;
        for(int j=0;j<4;j++){
            int k=first+j,e=plat_enc(EN_K1+j);
            if(e){lane_manual(lane_for_ctrl(k));ctrl[k]=twlim(ctrl[k]+tw_param_delta(k,EN_K1+j,e,now),lower[k],upper[k]);}
        }
        int preset=plat_enc(EN_PRESET),algo=plat_enc(EN_ALGO);
        if(page==5){
            if(preset){lane_manual(lane_for_ctrl(RAIN_BRIGHT));ctrl[RAIN_BRIGHT]=twlim(ctrl[RAIN_BRIGHT]+tw_param_delta(RAIN_BRIGHT,EN_PRESET,preset,now),0,100);}
            if(algo){lane_manual(lane_for_ctrl(RAIN_TILT));ctrl[RAIN_TILT]=twlim(ctrl[RAIN_TILT]+tw_param_delta(RAIN_TILT,EN_ALGO,algo,now),0,100);}
        }
        tw_move(now);return;
    }
    int algo_delta=plat_enc(EN_ALGO),bank_delta=plat_enc(EN_PRESET);
    int sky_changed=0;
    if(page==2&&algo_delta)tw_harmony_pull=twlim(tw_harmony_pull+algo_delta,0,100);
    if(page==0){
        if(down&(1u<<B_SEL)){sky_full=!sky_full;if(!sky_full&&!sky_playable(sky_idx))sky_changed=sky_group(1);note_tw(sky_full?"All known bodies":"Playable only");}
        if(down&(1u<<B_OCTUP))sky_changed=sky_group(1);
        if(down&(1u<<B_OCTDN))sky_changed=sky_group(-1);
        if(bank_delta)sky_changed=sky_scroll(bank_delta);
        if(algo_delta)weather_apply(twlim(weather_idx+algo_delta,0,WX_N-1));
    }
    if(page==1&&bank_delta){lane_manual(lane_for_ctrl(NOISE_BANK));ctrl[NOISE_BANK]=twlim(ctrl[NOISE_BANK]+bank_delta,0,1);note_tw(ctrl[NOISE_BANK]?"Ocean LFO":"Classic LFO");}
    int changed=sky_changed;
    for(int j=0;j<4;j++){
        int e=plat_enc(EN_K1+j),k=page*4+j;
        if(!e)continue;
        if(k<2){
            if(!recording && ctrl[MODE] && ctrl[MODE]!=5){ctrl[MODE]=0;note_tw("Manual takeover");}
            changed=1;if(k==BEAT)sky_idx=0;
        }
        if(k==MODE && running){note_tw("Stop to change mode");continue;}
        if(k==MODE)elapsed=0;
        lane_manual(lane_for_ctrl(k));
        ctrl[k]=twlim(ctrl[k]+tw_param_delta(k,EN_K1+j,e,now),lower[k],upper[k]);
    }
    if(recording==1 && changed){
        uint32_t t=now-start_ms;
        tw_store_point(t);
    }
    tw_move(now);
}
void app_panic(void){running=0;recording=0;lane_arm=0;lane_override=0;dsp.gate=0;memset(&eg,0,sizeof eg);tw_stage=tw_meter=0;memset(&reg,0,sizeof reg);rain_stage=rain_meter=0;rain.mix=0;}
void app_init(void){
    const int initial[]={20000,783,0,0,0,25,0,0,0,0,60,60,1,1,100,1,0,60,50,50,48,75,0,25,100,50,130,50,80,130,0};
    for(int i=0;i<31;i++)ctrl[i]=initial[i];
    memset(&eg,0,sizeof eg);tw_trig=tw_kill=0;tw_stage=tw_meter=0;
    memset(&dsp,0,sizeof dsp);memset(&reg,0,sizeof reg);rain_init();rain_stage=rain_meter=0;vis_publish(0,0,0);
    air_fl[0]=(air_filter){0x23456789u};air_fl[1]=(air_filter){0x97eab43du};
    page=running=recording=dirty=save_pending=tw_idx=0;sky_idx=3;sky_full=weather_idx=0;enc_reset();
    last_draw=0;msg=0;elapsed=last_btn=stop_ms=last_turn[0]=last_turn[1]=0;
    int ok=plat_store_load(OBJ_TAKE,&take,sizeof take)==(int)sizeof take &&
        take.magic==TW_MAGIC && take.count>=2 && take.count<=TW_CAP && take.p[0].ms==0;
    for(uint32_t j=0;ok && j<take.count;j++){
        Knot k=take.p[j];ok=k.c>=6000 && k.c<=60000 && k.b<=8000 && k.ms<=60000 && (!j||k.ms>take.p[j-1].ms);
    }
    if(!ok)memset(&take,0,sizeof take);
    lane_init();
}
#include "panel.h"
