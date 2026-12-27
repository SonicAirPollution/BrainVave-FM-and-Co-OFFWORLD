/* SPDX-License-Identifier: MPL-2.0 */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

/* SPDX-License-Identifier: MPL-2.0
 * Braintrain FM. Shared vector mark for boot and performance views. */
static void brain_title(int y){
    tw_text(86,y,"Braintrain",1,K_TEXT);
    cv_round(139,y+1,32,17,5,K_PAD);
    tw_text(155,y+2,"FM",0,K_BG);
}
/* Exact phase relationship of the dry stereo oscillators, anchored to
 * a rising left-channel crossing. Muted traces remain a quiet centerline. */
static TwVisual brain_visual(void){
    static TwVisual v;
    uint32_t a=vis_seq;
    if(!(a&1u)){
        TwVisual tmp=vis_audio;
        if(a==vis_seq)v=tmp;
    }
    if(!running && tw_stage==TW_IDLE && dsp.gate==0){v.gate=0;v.env=0;}
    if(!rain_stage&&rain.mix==0){v.rain_mix=0;v.rain_env=0;}
    return v;
}
static int brain_current_gap(const TwVisual *v);
static void brain_scope(int cy,const TwVisual *v){
    const int left=8,width=224,amp=25;
    uint16_t grid=RGB(17,30,46),mid=RGB(29,48,62);
    const uint16_t ink[]={RGB(31,119,108),RGB(145,76,64)};
    const uint16_t center_ink[]={RGB(80,235,204),RGB(255,154,112)};
    int gap=brain_current_gap(v);
    for(int x=left;x<232;x+=28)cv_rect(x,30,1,69,grid);
    for(int y=32;y<=96;y+=16)cv_rect(left,y,width,1,grid);
    cv_rect(left,cy,width,1,mid);
    if(v->c<1.0f||v->gate<0.00001f)return;
    uint32_t phase[2]={0u,v->pr-v->pl};
    uint32_t step[2];
    float scale=4294967296.0f*3.0f/(float)(width-1);
    step[0]=(uint32_t)(scale*(v->c-0.5f*v->b)/v->c);
    step[1]=(uint32_t)(scale*(v->c+0.5f*v->b)/v->c);
    float gain[2];
    gain[0]=v->l;gain[1]=v->r;
    for(int ch=0;ch<2;ch++){
        gain[ch]*=4.0f;gain[ch]*=v->gate;
        if(gain[ch]<0.0f)gain[ch]=0.0f;
        if(gain[ch]>1.0f)gain[ch]=1.0f;
    }
    int last[2]={cy,cy};
    for(int i=0;i<width;i++){
        for(int ch=0;ch<2;ch++){
            float wave=tw_sine(phase[ch]);
            float yval=gain[ch]*wave;
            int y=cy-(int)(amp*yval);
            if(!i)last[ch]=y;
            int lo=y<last[ch]?y:last[ch],hi=y>last[ch]?y:last[ch];
            if(gain[ch]>0.00001f){
                int x=left+i,focus=x>=116-gap&&x<=124+gap;
                cv_rect(x,lo,1,hi-lo+1+focus,focus?center_ink[ch]:ink[ch]);
            }
            last[ch]=y;phase[ch]+=step[ch];
        }
    }
}
/* The side bars are a visualization of the current noise modulation
 * waveform, not a spectrum analyzer or invented time animation.
 * Envelope, color/level slew, LFO shape/phase/depth and target all
 * come from the same audio block. Spatial phase offset shows the shape. */
static int brain_wave_height(const TwVisual *v,int side,int offset){
    float env=v->env;
    if(env<0.0f)env=0.0f;if(env>1.0f)env=1.0f;
    float vol=v->noise*(1.0f/0.22f);
    if(vol<0.0f)vol=0.0f;if(vol>1.0f)vol=1.0f;
    float depth=v->depth;
    if(depth<0.0f)depth=0.0f;if(depth>1.0f)depth=1.0f;
    uint32_t ph=v->ph-(uint32_t)offset*0x03B93A6Fu;
    float w=noise_wave(v->shape,ph,v->noise_bank_mix);
    float shape=1.0f-depth*(1.0f+w)*0.5f;
    if(v->dest==1){
        float pan=depth*w;
        shape=side<0?(pan>0?1-pan:1):(pan<0?1+pan:1);
    }else if(v->dest==2){
        /* Filter depth narrows the visible bar, rather than claiming
           the display is an actual filtered RMS measurement. */
        shape=1.0f-0.85f*depth*(1.0f+w)*0.5f;
    }else if(v->dest==3){
        /* Stereo width modulates the spread of bars around the brain. */
        shape=1.0f-depth*(1.0f+w)*0.5f*(float)offset/50.0f;
    }
    if(shape<0.0f)shape=0.0f;if(shape>1.0f)shape=1.0f;
    float h=31.0f*env;h*=vol;h*=shape;
    h*=(float)(60-offset);h*=1.0f/60.0f;
    return (int)(h+0.5f);
}
/* Rolling surf, using the real noise envelope and LFO amplitude
 * for wave height, and the same audio phase for crest movement.
 * Two asymmetric ocean profiles make a horizon and foreground surf;
 * this is an illustrative view, not a waveform/RMS measurement. */
static int brain_bar_height(const TwVisual *v,int side,int i){return brain_wave_height(v,side,i*5);}
static int brain_surf_y(const TwVisual *v,int side,int i,int foreground,int cy){
    int h=brain_wave_height(v,side,i);
    if(!h)return cy+18;
    uint32_t ph=v->ph+(uint32_t)i*0x08000000u+(foreground?0u:0x64000000u);
    float wave=ocean_frame(foreground?1:0,ph);
    float profile=(1.0f-wave)*.5f;
    float height=(float)h*(foreground?1.55f:1.0f);
    height*=.18f+.82f*profile;
    return twlim(cy+(foreground?19:10)-(int)(height+.5f),30,cy+19);
}
/* Visual spacing maps the beat's actual frequency across EEG reference
 * ranges. Purely illustrative, not a claim about brain physiology. */
static int brain_gap(int hundredths){
    int b=twlim(hundredths,0,8000);
    if(b<=400)return b*3/400;
    if(b<=800)return 3+(b-400)*3/400;
    if(b<=1300)return 6+(b-800)*2/500;
    if(b<=3000)return 8+(b-1300)*2/1700;
    return 10+(b-3000)*2/5000;
}
static int brain_current_gap(const TwVisual *v){
    int b=v->gate>.00001f?(int)(v->b*100.0f+.5f):ctrl[BEAT];
    return brain_gap(b);
}
static void brain_noise_ribbon(int cy,int side,int gap,const TwVisual *v,uint16_t ink){
    const int base=cy+19;
    uint16_t deep=side<0?RGB(14,39,50):RGB(47,30,40);
    uint16_t water=side<0?RGB(21,83,82):RGB(100,50,45);
    uint16_t far=side<0?RGB(37,111,113):RGB(135,72,64);
    uint16_t foam=side<0?RGB(178,242,230):RGB(255,208,187);
    int prior=base,back_prior=base;
    for(int i=0;i<=50;i++){
        int x=120+side*(54+i+gap);
        int h=brain_wave_height(v,side,i);
        if(h<=0){cv_rect(x,base,1,1,RGB(33,49,65));prior=back_prior=base;continue;}
        int back=brain_surf_y(v,side,i,0,cy),front=brain_surf_y(v,side,i,1,cy);
        if(!i){back_prior=back;prior=front;}
        if(back<base)cv_rect(x,back,1,base-back+1,deep);
        cv_rect(x,back<back_prior?back:back_prior,1,(back>back_prior?back-back_prior:back_prior-back)+1,far);
        if(front<base)cv_rect(x,front,1,base-front+1,water);
        int low=front<prior?front:prior,high=front>prior?front:prior;
        cv_rect(x,low,1,high-low+1,ink);
        /* Crest foam follows the steepening breaking-water profile. */
        if(h>=5&&front<=base-h&&i%4!=3)cv_rect(x,front,1,1,foam);
        prior=front;back_prior=back;
    }
}
/* A small plasma bridge between the hemispheres. Its evolving path
 * follows the actual oscillator phase difference, not a random clock;
 * only the tiny arc changes brightness, never the whole screen. */
static void brain_plasma_arc(int cy,int gap,const TwVisual *v){
    if(v->gate<.00001f||(v->l<.00001f&&v->r<.00001f))return;
    uint32_t ph=v->pr-v->pl;
    float wave=tw_sine(ph);float strength=(.5f+.5f*wave)*v->gate;
    int charge=twlim((int)(strength*12.0f),0,12);
    int prev=cy;
    uint16_t halo=RGB(25,60+2*charge,105+5*charge),core=eg_ink[2]; /* same blue as the ADSR sustain accent */
    /* The endpoints move with the hemispheres. Every few columns
       create a kink, with a thin glow following each connected segment. */
    int width=8+2*gap,left=116-gap;
    for(int i=0;i<=width;i++){
        uint32_t q=ph+((uint32_t)(i/3)*0x3D5A76A9u);
        int y=cy+(i==0||i==width?0:(int)((q>>28)&7u)-3);
        if(i==0)prev=y;
        int lo=y<prev?y:prev,hi=y>prev?y:prev,x=left+i;
        cv_rect(x,lo-1,1,hi-lo+3,halo);
        cv_rect(x,lo,1,hi-lo+1,core);
        prev=y;
    }
    for(int i=1;i<width;i++){
        uint32_t q=ph+((uint32_t)(i/2)*0x2BAD53DFu);
        int y=cy-10+(int)((q>>29)&3u)-1;
        cv_rect(left+i,y,1,2,RGB(46+4*charge,85+5*charge,165+5*charge));
    }
}
static void brain_mark(int cy,const TwVisual *v){
    int gap=brain_current_gap(v);
    /* Both lobes use the same path. A negative x starts a fresh trace. */
    static const int8_t trace[][2]={
      {-4,-27},{7,-32},{12,-34},{18,-34},{23,-31},{26,-26},{32,-25},
      {37,-21},{40,-15},{40,-10},{45,-5},{46,1},{44,7},{41,10},{41,17},
      {37,23},{31,26},{26,26},{22,32},{17,35},{10,35},{6,32},{4,28},{4,-27},
      {-4,-17},{13,-17},{19,-11},{19,-5},{26,2},{34,2},
      {-26,-26},{26,-20},{32,-14},{32,-10},
      {-4,8},{12,8},{19,1},{19,-5},
      {-10,35},{10,24},{17,17},{24,17},{29,12},{36,12},
      {-26,26},{22,22},{22,17}
    };
    for(int side=-1;side<=1;side+=2){
        uint16_t c=side<0?K_PAD:K_BASS;
        int x=0,y=0;
        for(unsigned j=0;j<sizeof(trace)/sizeof(trace[0]);j++){
            int u=trace[j][0],v=trace[j][1];
            if(u<0){x=-u;y=v;continue;}
            while(x!=u||y!=v){
                cv_disc(120+side*(x+gap),cy+y,1,c);
                x+=(u>x)-(u<x);y+=(v>y)-(v<y);
            }
        }
        cv_disc(120+side*(34+gap),cy+2,3,c);
        cv_disc(120+side*(32+gap),cy-10,2,K_TEXT);
        cv_disc(120+side*(36+gap),cy+12,2,K_TEXT);
        brain_noise_ribbon(cy,side,gap,v,c);
    }
    brain_plasma_arc(cy,gap,v);
}
