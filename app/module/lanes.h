/* SPDX-License-Identifier: MPL-2.0
 * Twenty-nine independent parameter lanes. Fixed storage and integer timing.
 * Only resolved control targets are written; audio runs its existing slews. */
#define LANE_N 29
#define LANE_STORAGE_N 29
#define LANE_STEPS 64
#define LANE_BANK 16
#define LANE_BANKS 4
#define LANE_MAGIC 0x54574c07u
#define LANE_LEGACY_MAGIC 0x54574c06u
#define LANE_64_MAGIC 0x54574c05u
#define LANE_COUNT_MAGIC 0x54574c04u
#define LANE_CURVE_MAGIC 0x54574c03u
#define LANE_PREV_MAGIC 0x54574c02u
#define LANE_OLD_MAGIC 0x54574c01u
#define LANE_ALL ((1u<<LANE_N)-1u)
#define LANE_DISCRETE ((1u<<2)|(1u<<7)|(1u<<28))
typedef struct {
    uint32_t magic,enabled,linear;
    uint16_t seconds,reserved;
    uint16_t value[LANE_STORAGE_N][LANE_STEPS];
    uint16_t steps[LANE_STORAGE_N][LANE_BANKS]; /* four white-key banks */
    uint32_t rounded; /* subset of linear: smooth S-curve */
    uint8_t count[LANE_STORAGE_N]; /* number of visible and timed steps, 1..64 */
} LanePattern;
static LanePattern lanes;
typedef struct {uint32_t magic,enabled,linear;uint16_t seconds,reserved;
 uint16_t value[27][64];uint16_t steps[27][4];uint32_t rounded;uint8_t count[27];
} LaneLegacy;
typedef struct {uint32_t magic,enabled,linear;uint16_t seconds,reserved;
 uint16_t value[26][64];uint8_t small[3][64];uint16_t steps[29][4];uint32_t rounded;uint8_t count[29];
} LaneCompact;
static union {LaneLegacy old;LaneCompact packed;} lane_io PLAT_POOL;
typedef char lane_fits[(sizeof(LaneCompact)<=3840)?1:-1];

static uint32_t lane_arm,lane_override,lane_last_keys;
static int lane_sel,lane_step,lane_all,lane_dirty,lane_sel_held,lane_sel_used;
static uint16_t lane_hold;
static uint32_t lane_press_time[LANE_BANK];
static uint8_t lane_press_owner[LANE_BANK],lane_press_step[LANE_BANK];
static int lane_last_record[LANE_N];
static const char *const lane_names[LANE_N]={
 "Carrier Hz","Beat Hz","Noise type","Noise level","LFO depth","LFO rate",
 "LFO morph","LFO target","Left level","Right level","Attack","Decay",
 "Sustain","Release","Rain level","Rain density","Drop size","Drop velocity","Rain bright","Rain tilt","Wind depth","Wind rate","Wind shape","Wind direction","Rain attack","Rain decay","Rain sustain","Rain release","Noise LFO bank"};
static const int lane_ctrl[LANE_N]={CENTER,BEAT,COLOR,NOISE,DEPTH,RATE,SHAPE,DEST,
 LEFTVOL,RIGHTVOL,TW_A,TW_D,TW_S,TW_R,RAIN_VOL,RAIN_DENS,RAIN_SIZE,RAIN_VEL,RAIN_BRIGHT,RAIN_TILT,WIND_DEPTH,WIND_RATE,WIND_SHAPE,WIND_DIR,RAIN_A,RAIN_D,RAIN_S,RAIN_R,NOISE_BANK};
static volatile int *lane_ptr(int l){return &ctrl[lane_ctrl[l]];}
static int lane_min(int l){return lower[lane_ctrl[l]];}
static int lane_max(int l){return upper[lane_ctrl[l]];}
static int lane_value(int l){return *lane_ptr(l);}
static int lane_for_ctrl(int c){for(int l=0;l<LANE_N;l++)if(lane_ctrl[l]==c)return l;return -1;}
static uint32_t lane_duration(void){return (uint32_t)lanes.seconds*1000u;}
static int lane_on(int l,int s){return !!(lanes.steps[l][s>>4]&(1u<<(s&15)));}
static void lane_flip(int l,int s){lanes.steps[l][s>>4]^=(uint16_t)(1u<<(s&15));}
static void lane_enable_point(int l,int step){
    lanes.steps[l][step>>4]|=(uint16_t)(1u<<(step&15));
}
static void lane_endpoints(int l,int n){
    for(int b=0;b<LANE_BANKS;b++)lanes.steps[l][b]=0;
    lane_enable_point(l,0);lane_enable_point(l,n-1);
}
static void lane_resize(int l,int n){
    int old=lanes.count[l],sparse=1;
    if(n==old)return;
    /* Move the end anchor if this is an untouched two-endpoint
       lane. Explicitly edited patterns retain their stored masks. */
    for(int i=0;i<LANE_STEPS;i++){
        int should=i==0||i==old-1;
        if(lane_on(l,i)!=should){sparse=0;break;}
    }
    if(sparse){
        lanes.value[l][n-1]=lanes.value[l][old-1];
        lane_endpoints(l,n);
    }
    lanes.count[l]=(uint8_t)n;lane_dirty=1;
}
static int lane_any(int l){
    int n=lanes.count[l];
    for(int b=0;b<LANE_BANKS;b++){
        int rem=n-b*LANE_BANK;
        if(rem<=0)break;
        int k=rem>LANE_BANK?LANE_BANK:rem;
        if(lanes.steps[l][b]&((1u<<k)-1u))return 1;
    }
    return 0;
}
static void lane_capture_reset(void){for(int l=0;l<LANE_N;l++)lane_last_record[l]=-1;}
static void lane_fill(int l,int v){for(int s=0;s<LANE_STEPS;s++)lanes.value[l][s]=(uint16_t)v;}
static void lane_defaults(void){
    memset(&lanes,0,sizeof lanes);
    lanes.magic=LANE_MAGIC;lanes.seconds=16;lanes.linear=LANE_ALL&~LANE_DISCRETE;
    for(int l=0;l<LANE_N;l++){lane_fill(l,lane_value(l));lanes.count[l]=16;lane_endpoints(l,16);}
}
enum {CURVE_SQUARE,CURVE_LINE,CURVE_ROUND};
static int lane_curve(int l){
    uint32_t b=1u<<l;
    return !(lanes.linear&b)?CURVE_SQUARE:(lanes.rounded&b)?CURVE_ROUND:CURVE_LINE;
}
static void lane_set_curve(int l,int mode){
    uint32_t b=1u<<l;
    if(b&LANE_DISCRETE)mode=CURVE_SQUARE;
    if(mode==CURVE_SQUARE)lanes.linear&=~b;else lanes.linear|=b;
    if(mode==CURVE_ROUND)lanes.rounded|=b;else lanes.rounded&=~b;
}
/* Integer smoothstep (zero endpoint slopes). Exact endpoints and bounded
   intermediates across the full supported parameter range. */
static int lane_ease(int q){
    q=twlim(q,0,1024);
    return (q*q*(3072-2*q))>>20;
}
static int lane_valid(void){
    if(lanes.magic!=LANE_MAGIC || lanes.seconds<1 || lanes.seconds>3600 || lanes.reserved>1 ||
      (lanes.enabled&~LANE_ALL) || (lanes.linear&(~LANE_ALL|LANE_DISCRETE)) || (lanes.rounded&~lanes.linear))return 0;
    for(int l=0;l<LANE_N;l++){
        if(lanes.count[l]<1||lanes.count[l]>LANE_STEPS)return 0;
        for(int s=0;s<LANE_STEPS;s++)if(lanes.value[l][s]<lane_min(l)||lanes.value[l][s]>lane_max(l))return 0;
    }
    return 1;
}
static int lane_save(void){
    LaneCompact *p=&lane_io.packed;
    memset(p,0,sizeof *p);p->magic=LANE_MAGIC;p->enabled=lanes.enabled;p->linear=lanes.linear;p->seconds=lanes.seconds;p->reserved=lanes.reserved;p->rounded=lanes.rounded;
    for(int l=0;l<LANE_N;l++){
        if(l==2||l==7||l==28){int bank=l==2?0:l==7?1:2;for(int i=0;i<64;i++)p->small[bank][i]=(uint8_t)lanes.value[l][i];}
        else memcpy(p->value[l-(l>2)-(l>7)],lanes.value[l],128);
        memcpy(p->steps[l],lanes.steps[l],8);p->count[l]=lanes.count[l];
    }
    return plat_store_save(OBJ_LANES,p,sizeof *p);
}
static void lane_init(void){
    lane_sel=lane_step=lane_all=lane_dirty=lane_sel_held=lane_sel_used=0;
    lane_arm=lane_override=lane_last_keys=0;
    lane_hold=0;lane_capture_reset();lane_defaults();
    int n=plat_store_load(OBJ_LANES,&lane_io,sizeof lane_io);
    if(n==(int)sizeof(LaneCompact)&&lane_io.packed.magic==LANE_MAGIC){
        LaneCompact *p=&lane_io.packed;
        lanes.enabled=p->enabled;lanes.linear=p->linear;lanes.seconds=p->seconds;lanes.reserved=p->reserved;lanes.rounded=p->rounded;
        for(int l=0;l<LANE_N;l++){
            if(l==2||l==7||l==28){int bank=l==2?0:l==7?1:2;for(int i=0;i<64;i++)lanes.value[l][i]=p->small[bank][i];}
            else memcpy(lanes.value[l],p->value[l-(l>2)-(l>7)],128);
            memcpy(lanes.steps[l],p->steps[l],8);lanes.count[l]=p->count[l];
        }
    }else if(n==(int)sizeof(LaneLegacy)&&lane_io.old.magic==LANE_LEGACY_MAGIC){
        LaneLegacy *p=&lane_io.old;const uint32_t mask=(1u<<14)-1u;
        lanes.enabled=p->enabled&mask;lanes.linear=(lanes.linear&~mask)|(p->linear&mask);
        lanes.rounded=p->rounded&mask;lanes.seconds=p->seconds;lanes.reserved=p->reserved;
        for(int l=0;l<14;l++){
            memcpy(lanes.value[l],p->value[l],128);memcpy(lanes.steps[l],p->steps[l],8);lanes.count[l]=p->count[l];
        }
    }
    if(!lane_valid())lane_defaults();
}
static int lane_position(int l,uint32_t t){
    int n=lanes.count[l];
    uint32_t dur=lane_duration();
    return t>=dur?n-1:(int)(t*n/dur);
}
static int lane_at(int l,uint32_t t){
    int n=lanes.count[l];
    uint32_t dur=lane_duration();
    if(!lane_any(l))return lane_value(l);
    if(t>=dur){
        for(int i=n-1;i>=0;i--)if(lane_on(l,i))return lanes.value[l][i];
    }
    uint32_t pos=t*n;
    int i=(int)(pos/dur),prev=i;
    /* Hold or ramp between enabled points only. A non-looping take
       leaves the manual target alone until its first enabled point. */
    while(prev>=0 && !lane_on(l,prev))prev--;
    if(prev<0){
        if(!ctrl[REPEAT])return lane_value(l);
        for(prev=-1;prev>=-n;prev--)
            if(lane_on(l,prev+n))break;
    }
    int v=lanes.value[l][(prev+n)%n];
    if(!(lanes.linear&(1u<<l)))return v;
    int next=prev+1;
    while(next<n && !lane_on(l,(next+n)%n))next++;
    if(next>=n){
        if(!ctrl[REPEAT])return v;
        for(next=n;next<2*n;next++)
            if(lane_on(l,next-n))break;
    }
    int frac=(int)((pos%dur)*1024u/dur);
    int delta=(int)lanes.value[l][next%n]-v;
    int numer=(i-prev)*1024+frac;
    int denom=(next-prev)*1024;
    if(lanes.rounded&(1u<<l))return v+delta*lane_ease(numer*1024/denom)/1024;
    /* Unsigned product fits: the largest span is 64*1024 and
       the largest parameter delta is 54000, below UINT32_MAX. */
    uint32_t mag=(uint32_t)(delta<0?-delta:delta);
    int d=(int)(mag*(uint32_t)numer/(uint32_t)denom);
    return v+(delta<0?-d:d);
}
static void lane_apply(uint32_t t,uint32_t exclude){
    uint32_t active=lanes.enabled&~exclude;
    for(int l=0;l<LANE_N;l++)if(active&(1u<<l))*lane_ptr(l)=lane_at(l,t);
}
static void lane_capture(uint32_t t){
    for(int l=0;l<LANE_N;l++)if(lane_arm&(1u<<l)){
        int step=lane_position(l,t);
        uint16_t v=(uint16_t)lane_value(l);
        if(lane_last_record[l]==v)continue;
        lane_last_record[l]=v;
        lane_enable_point(l,step);
        /* Hold the most recent recorded value through unvisited steps. */
        for(int s=step;s<lanes.count[l];s++)lanes.value[l][s]=v;
    }
    lane_dirty=1;
}
static void lane_manual(int l){
    if(l>=0 && running && ctrl[MODE]==5 && recording!=2)lane_override|=1u<<l;
    else if(l>=0 && recording==2 && !(lane_arm&(1u<<l)))lane_override|=1u<<l;
}
/* Preset changes seed their corresponding lanes but not unrelated
 * ones. A flat, endpoint-only lane is still a blank canvas: populate
 * every stored value so changing the step count later stays flat.
 * Programmed lanes retain later points, masks, timing and curves.
 * A live recording owns its timeline; let lane_capture write the
 * preset change at the actual current step instead of rewriting history. */
static void lane_seed_preset(int l,int v){
    if(l<0||l>=LANE_N||recording)return;
    v=twlim(v,lane_min(l),lane_max(l));
    int n=lanes.count[l],blank=1,first=lanes.value[l][0];
    for(int i=0;i<LANE_STEPS;i++){
        if(lanes.value[l][i]!=first||lane_on(l,i)!=(i==0||i==n-1)){blank=0;break;}
    }
    if(blank){
        if(first!=v){lane_fill(l,v);lane_dirty=1;}
    }else{
        if(first!=v||!lane_on(l,0)){lanes.value[l][0]=(uint16_t)v;lane_enable_point(l,0);lane_dirty=1;}
    }
}
static void lane_edit(uint32_t down,uint32_t buttons,uint32_t keys,uint32_t keydown,uint32_t now){
    int e1=plat_enc(EN_K1),e2=plat_enc(EN_K2),e3=plat_enc(EN_K3),e4=plat_enc(EN_K4);
    int fine=0,curve=plat_enc(EN_ALGO),toggle=0;
    if(buttons&(1u<<B_SEL)){
        if(!lane_sel_held){lane_sel_held=1;lane_sel_used=0;}
        if(e3){fine=e3;e3=0;lane_sel_used=1;}
    }else if(lane_sel_held){toggle=!lane_sel_used;lane_sel_held=lane_sel_used=0;}
    int units=plat_enc(EN_PRESET);
    lane_sel=twlim(lane_sel+e1,0,LANE_N-1);
    if((down&((1u<<B_OCTDN)|(1u<<B_OCTUP)))&&!recording){
        if(!running){
            int d=!!(down&(1u<<B_OCTUP))-!!(down&(1u<<B_OCTDN));
            lane_resize(lane_sel,twlim(lanes.count[lane_sel]+d,1,64));
        }else note_tw("Stop to set steps");
    }
    if(units && !recording){lanes.reserved=(uint16_t)(units>0);lane_dirty=1;}
    static const uint8_t white[]=PLAT_WHITE_KEYS,black[]=PLAT_BLACK_KEYS;
    if(!recording){
        for(int i=4;i<7;i++)if(keydown&(1u<<black[i])){
            if(!running){lane_resize(lane_sel,16<<(i-4));}
            else note_tw("Stop to set steps");
        }
    }
    int n=lanes.count[lane_sel];
    lane_step=twlim(lane_step+e2,0,n-1);
    for(int b=0;b<LANE_BANKS;b++)if((keydown&(1u<<black[b]))&&b*LANE_BANK<n)
        lane_step=twlim(b*LANE_BANK+lane_step%LANE_BANK,0,n-1);
    int first=(lane_step/LANE_BANK)*LANE_BANK;
    for(int i=0;i<LANE_BANK;i++){
        uint16_t stepbit=(uint16_t)(1u<<i);
        int point=first+i;
        if(point>=n){lane_hold&=(uint16_t)~stepbit;continue;}
        if(keydown&(1u<<white[i])){
            lane_step=point;
            if(recording!=2){
                lane_hold|=stepbit;lane_press_time[i]=now;
                lane_press_owner[i]=(uint8_t)lane_sel;lane_press_step[i]=(uint8_t)point;
            }
        }
        if(!(keys&(1u<<white[i])) || lane_press_owner[i]!=lane_sel || lane_press_step[i]!=point || recording==2)lane_hold&=(uint16_t)~stepbit;
        if((lane_hold&stepbit) && now-lane_press_time[i]>=450){
            lane_flip(lane_sel,point);
            lane_dirty=1;lane_hold&=(uint16_t)~stepbit;lane_override&=~(1u<<lane_sel);
            note_tw(lane_on(lane_sel,point)?"Step ON":"Step OFF");
        }
    }
    if(recording==2)return;
    uint32_t bit=1u<<lane_sel;
    if(down&(1u<<B_GLO))lane_all=!lane_all;
    if(toggle){lanes.enabled^=bit;lane_dirty=1;}
    if(e3||fine){
        lanes.enabled|=bit;
        int delta=tw_param_delta(lane_ctrl[lane_sel],EN_K3,e3,now);
        int v=lanes.value[lane_sel][lane_step]+delta+fine;
        lanes.value[lane_sel][lane_step]=(uint16_t)twlim(v,lane_min(lane_sel),lane_max(lane_sel));
        lane_override&=~bit;lane_dirty=1;
    }
    if(curve && !(LANE_DISCRETE&bit)){
        lane_set_curve(lane_sel,twlim(lane_curve(lane_sel)+curve,CURVE_SQUARE,CURVE_ROUND));
        lane_dirty=1;
    }
    if(down&(1u<<B_ARP)){
        int v=lanes.value[lane_sel][lane_step];
        for(int s=0;s<n;s++)lanes.value[lane_sel][s]=(uint16_t)v;
        lanes.enabled|=bit;lane_dirty=1;
    }
    if(e4 && !running){
        e4*=((const int[]){1,2,5,10})[enc_tier(EN_K4,e4,now)];
        if(lanes.reserved){
            int minutes=e4>0?lanes.seconds/60:(lanes.seconds+59)/60;
            lanes.seconds=(uint16_t)(60*twlim(minutes+e4,1,60));
        }else lanes.seconds=(uint16_t)twlim(lanes.seconds+e4,1,3600);
        lane_dirty=1;
    }
    else if(e4)note_tw("Stop to set length");
}
