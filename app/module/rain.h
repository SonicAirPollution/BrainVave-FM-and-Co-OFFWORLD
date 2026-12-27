/* SPDX-License-Identifier: MPL-2.0
 * Two banks of independent grain collisions. Event-time selection only,
 * no voice steals, no audio heap, no trigonometry in the event path. */
typedef struct {float a,b,hit,c,d,tap;int life;} RainMode;
#include "rain_modes.h"
typedef struct {
    const RainMode *mode;
    float x,y,u,v,left,right;
    int remaining;
} RainVoice;
#include "wind_table.h"
static struct {
    RainVoice voices[12];
    uint32_t seed;
    int ticks;
    float density,bright,size,velocity,flow,tilt,flow_goal,tilt_goal,mix,lp_l,lp_r;
    float wind,drift,wind_shape,wind_depth;uint32_t wind_phase,hit_total[2];
#ifdef TW_RAIN_TEST
    unsigned hits[2],blocked[2];
#endif
} rain;
static void rain_init(void){
    memset(&rain,0,sizeof rain);
    rain.seed=0xd72a694bu;
    rain.density=0.60f;rain.bright=0.48f;rain.size=0.5f;rain.velocity=0.5f;rain.wind_shape=100;
    rain.flow=0.55f;
}
static inline float rain_random(void){
    uint32_t x=rain.seed;
    x^=x<<13;x^=x>>17;x^=x<<5;rain.seed=x;
    return (x>>8)*(1.0f/16777216.0f);
}
static void rain_hit(int drop){
    int i=drop?8:0,limit=drop?12:8;
    for(;i<limit && rain.voices[i].remaining;i++){}
    if(i==limit){
#ifdef TW_RAIN_TEST
        rain.blocked[drop]++;
#endif
        return;
    }
#ifdef TW_RAIN_TEST
    rain.hits[drop]++;
#endif
    rain.hit_total[drop]++;
    float p=rain_random(),t=rain.bright;
    t+=0.30f*(0.5f-rain.size)+0.15f*(rain.velocity-0.5f)+0.12f*rain.wind;
    if(t<0)t=0;if(t>1)t=1;
    /* Skew the continuous distribution of striking points toward higher
       or lower modes while retaining variation at the control limits. */
    p+=0.94f*(2*t-1)*p*(1-p);
    int index=twlim((int)(32*p),0,31)+32*drop;
    const RainMode *mode=&rain_modes[index];
    RainVoice *v=&rain.voices[i];
    float q=rain_random(),energy=(drop?0.17f:0.22f)+(drop?0.37f:0.48f)*q*q;
    /* Droplet mass and impact speed change collision energy, independent
       of the event arrival rate. Existing resonances ring naturally. */
    energy*=0.35f+0.65f*rain.size;
    energy*=0.08f+0.92f*rain.velocity*rain.velocity;
    float pan=(rain_random()-0.5f)*1.18f+0.20f*rain.tilt+0.45f*rain.drift;
    if(pan<-1)pan=-1;if(pan>1)pan=1;
    if(rain_random()<0.5f)energy=-energy;
    v->mode=mode;v->remaining=mode->life;
    v->x=mode->hit*energy;v->y=0;
    v->u=mode->tap*energy*(0.2f+0.45f*rain_random());v->v=0;
    v->left=0.75f-0.54f*pan;v->right=0.75f+0.54f*pan;
}
static inline float rain_soft(float x){
    /* C1 rational saturation, bounded by +/-1. */
    x=fm_clampf(x,-3.0f,3.0f);
    return x*(27.0f+x*x)/(27.0f+9.0f*x*x);
}
static float wind_frame(int bank,uint32_t ph){
    unsigned i=ph>>25,j=(i+1)&127u;
    float f=(float)((ph>>9)&65535u)*(1.0f/65536.0f);
    float v=wind_table[bank][i],w=wind_table[bank][j];
    return (v+(w-v)*f)*(1.0f/32768.0f);
}
static float wind_wave(float shape,uint32_t ph){
    if(shape>=300.0f)return wind_frame(3,ph);
    if(shape<0)shape=0;
    int b=(int)(shape*.01f);if(b>2)b=2;
    float f=(shape-100*b)*.01f;
    float x=wind_frame(b,ph),y=wind_frame(b+1,ph);
    return x+(y-x)*f;
}
static void rain_tick(uint32_t wind_step,float *l,float *r){
    if(--rain.ticks<=0){
        rain.ticks=12000+(int)(65000*rain_random());
        rain.flow_goal=rain_random();
        rain.tilt_goal=2*rain_random()-1;
    }
    rain.flow+=(rain.flow_goal-rain.flow)*0.00009f;
    /* Tilt is a virtual rainstick orientation: horizontal near 50,
       either vertical direction at the ends. Gravity drives grain flow. */
    float orientation=ctrl[RAIN_TILT]*0.02f-1.0f;
    float tilt_goal=orientation+0.12f*rain.tilt_goal;
    if(tilt_goal<-1.0f)tilt_goal=-1.0f;
    if(tilt_goal>1.0f)tilt_goal=1.0f;
    rain.tilt+=(tilt_goal-rain.tilt)*0.00012f;
    rain.density+=(0.01f*ctrl[RAIN_DENS]-rain.density)*0.0006f;
    rain.bright+=(0.01f*ctrl[RAIN_BRIGHT]-rain.bright)*0.0006f;
    rain.size+=(0.01f*ctrl[RAIN_SIZE]-rain.size)*0.0006f;
    rain.velocity+=(0.01f*ctrl[RAIN_VEL]-rain.velocity)*0.0006f;
    rain.wind_depth+=(0.01f*ctrl[WIND_DEPTH]-rain.wind_depth)*0.0006f;
    rain.wind_shape+=(ctrl[WIND_SHAPE]-rain.wind_shape)*0.0006f;
    rain.wind_phase+=wind_step;
    float gust=wind_wave(rain.wind_shape,rain.wind_phase);
    rain.wind+=((rain.wind_depth*gust)-rain.wind)*0.001f;
    float direction=(ctrl[WIND_DIR]*.02f-1.0f)*rain.wind_depth+rain.wind;
    if(direction<-1)direction=-1;if(direction>1)direction=1;
    rain.drift+=(direction-rain.drift)*0.001f;
    float slope=rain.tilt<0?-rain.tilt:rain.tilt;
    float flux=(0.50f+rain.flow)*rain.density*(0.13f+1.4f*slope);
    flux*=1.0f+0.65f*rain.wind;
    float grains=1600.0f-1200.0f*rain.size;
    float drops=5.0f+80.0f*rain.size*rain.size;
    if(rain_random()<flux*(grains/44100.0f))rain_hit(0);
    if(rain_random()<flux*(drops/44100.0f))rain_hit(1);
    float x=0,y=0;
    for(int i=0;i<12;i++){
        RainVoice *v=rain.voices+i;
        if(!v->remaining)continue;
        const RainMode *m=v->mode;
        float z=v->x+v->u;
        if(v->remaining<32)z*=v->remaining*(1.0f/32.0f);
        v->remaining--;
        float next=m->a*v->x-m->b*v->y;
        v->y=v->x;v->x=next;
        next=m->c*v->u-m->d*v->v;
        v->v=v->u;v->u=next;
        x+=v->left*z;y+=v->right*z;
    }
    float filter=0.27f+0.65f*rain.bright+0.10f*rain.wind+0.08f*rain.velocity;
    if(filter<0.08f)filter=0.08f;if(filter>1)filter=1;
    float sx=rain_soft(2.05f*x),sy=rain_soft(2.05f*y);
    rain.lp_l+=filter*(sx-rain.lp_l);
    rain.lp_r+=filter*(sy-rain.lp_r);
    *l=rain.lp_l;*r=rain.lp_r;
}
