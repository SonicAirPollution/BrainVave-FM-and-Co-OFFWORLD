/* SPDX-License-Identifier: MPL-2.0 */
#define TW_BG RGB(8,15,32)
#define TW_BOX RGB(21,36,53)
#define TW_TX RGB(235,245,251)
#define TW_DIM RGB(157,184,207)
#define TW_C RGB(64,231,194)
#define TW_B RGB(255,142,107)
static void tw_num(char *d,unsigned x,int places){
    char rev[16];int n=0;
    do{rev[n++]=(char)('0'+x%10);x/=10;}while(x||n<=places);
    while(n){*d++=rev[--n];if(n && n==places)*d++='.';}
    *d=0;
}
static void tw_text(int x,int y,const char *s,int big,uint16_t col){
    const brainvave_font_t *f=big?&FONT_B:&FONT_XS;
    cv_text(x-text_w(f,s)/2,y,f,s,col);
}
#include "pitch_hint.h"
/* Full note with octave when it fits; a compact pitch class otherwise.
 * Every character is drawn separately from the numerical Hz value. */
static void tw_pitch(int x,int y,const char *value,uint32_t mhz,int room,uint16_t vc,uint16_t nc){
    char label[8];uint8_t g;
    pitch_hint(mhz,label,&g);
    int vw=text_w(&FONT_XS,value),nw=text_w(&FONT_XS,label);
    if(label[0]&&vw+3+nw>room){
        label[label[1]=='#'?2:1]=0;nw=text_w(&FONT_XS,label);
    }
    int w=vw+(label[0]?3+nw:0);
    int left=x-w/2;
    cv_text(left,y,&FONT_XS,value,vc);
    if(label[0])cv_text(left+vw+3,y,&FONT_XS,label,pitch_ink(TW_BG,nc,g));
}
#include "adsr_view.h"
#include "lane_view.h"
#define K_BG TW_BG
#define K_TEXT TW_TX
#define K_PAD TW_C
#define K_BASS TW_B
#define K_DIM TW_DIM
#include "brain_panel.h"
#include "rain_view.h"
static void tw_draw(void){
    if(page==4){lane_draw();return;}
    if(page>=5){rain_draw();return;}
    static const char *titles[]={"BrainVave FM","NOISE LFO","AUTOMATION","NOISE ENV"};
    static const char *ocean_names[]={"Swell","Break","Surf","Wash"};
    static const char *labels[]={"CARRIER","BEAT","NOISE","LEVEL","DEPTH","HZ","MORPH","TARGET","MODE","LOOP","LEFT","RIGHT","ATK s","DEC s","SUS %","REL s"};
    char buf[16];
    int p=page;
    int c=ctrl[CENTER],b=ctrl[BEAT];
    cv_begin(240,136,TW_BG);
    cv_text(7,6,&FONT_B,p==1&&ctrl[NOISE_BANK]?"OCEAN LFO":titles[p],TW_TX);
    const char *status=recording?"REC":running?"PLAY":tw_stage==TW_RELEASE?"TAIL":"STOP";
    cv_rect(174,4,60,21,recording?TW_B:running?TW_C:TW_BOX);
    tw_text(204,6,status,1,running?TW_BG:TW_TX);
    if(page==3){
        eg_chart(0);
    }else if(p==1){
        int pos=ctrl[SHAPE];
        cv_rect(4,30,232,69,TW_BOX);
        cv_rect(100,39,2,52,TW_DIM);
        cv_rect(97,36+51*pos/300,8,6,TW_B);
        for(int row=0;row<5;row++){
            int live=row==4;
            int center=live?64:39+17*row;
            int width=live?114:36;
            int x=live?114:55;
            uint16_t ink=live?TW_C:pos==row*100?TW_B:TW_DIM;
            if(!live)cv_text(8,center-7,&FONT_XS,ctrl[NOISE_BANK]?ocean_names[row]:shapes[row],ink);
            int last=center;
            for(int i=0;i<width;i++){
                uint32_t ph=i*(live?37675151u:119304647u);
                float v=ctrl[NOISE_BANK]?(live?ocean_wave((float)pos,ph):ocean_frame(row,ph)):(live?tw_wave((float)pos,ph):tw_frame(row,ph));
                int y=center-(int)((live?26:6)*v);
                if(!i)last=y;
                if(live && i%4==0)cv_rect(x+i,center,1,1,TW_DIM);
                cv_rect(x+i,y<last?y:last,1,(y<last?last-y:y-last)+1+live,ink);
                last=y;
            }
        }
    }else if(page==0){
        TwVisual live=brain_visual();
        brain_scope(64,&live);
        brain_mark(64,&live);
        tw_num(buf,10*c-5*b,3);tw_pitch(67,103,buf,10*c-5*b,101,TW_C,TW_C);
        tw_num(buf,10*c+5*b,3);tw_pitch(187,103,buf,10*c+5*b,101,TW_B,TW_B);
        tw_text(13,103,"L",0,TW_C);tw_text(137,103,"R",0,TW_B);
    }
    else for(int j=0;j<2;j++){
        int x=j*118+4;
        cv_rect(x,32,114,64,TW_BOX);
        tw_text(x+57,37,j?"BEAT  /  Hz":"CENTER  /  Hz",0,TW_DIM);
        tw_num(buf,j?b:c,2);tw_pitch(x+57,56,buf,10*(j?b:c),108,j?TW_B:TW_C,j?TW_B:TW_C);
        tw_num(buf,10*c+(j?5:-5)*b,3);
        cv_text(x+6,78,&FONT_XS,j?"R":"L",TW_DIM);
        tw_pitch(x+62,78,buf,10*c+(j?5:-5)*b,94,TW_TX,j?TW_B:TW_C);
    }
    if(page==0){
        const SkyPreset *sp=&sky_catalog[sky_idx];
        cv_text(6,119,&FONT_XS,sp->name,TW_C);
        const char *kind=sky_kind_names[sp->kind];
        int x=234-text_w(&FONT_XS,kind);
        if(sp->fold){char div[9]=" /2^";tw_num(div+4,sp->fold,0);x-=text_w(&FONT_XS,div);cv_text(x+text_w(&FONT_XS,kind),119,&FONT_XS,div,TW_B);}
        cv_text(x,119,&FONT_XS,kind,sp->kind==SKY_MEASURED?TW_C:TW_DIM);
    }else if(page==3){
        cv_text(7,120,&FONT_XS,recording?"Capturing":modes[ctrl[MODE]],TW_C);
        tw_num(buf,elapsed/100,1);tw_text(129,120,buf,0,TW_TX);
        cv_text(156,120,&FONT_XS,"s",TW_DIM);
        cv_text(177,120,&FONT_XS,ctrl[REPEAT]?"LOOP":"ONCE",TW_B);
    }else{
    cv_text(6,103,&FONT_S,recording?"Capturing":modes[ctrl[MODE]],TW_C);
    tw_num(buf,elapsed/100,1);tw_text(129,104,buf,0,TW_TX);
    cv_text(156,104,&FONT_XS,"s",TW_DIM);
    cv_text(177,104,&FONT_XS,ctrl[REPEAT]?"LOOP":"ONCE",TW_B);
    int dur=ctrl[MODE]==5?lane_duration():ctrl[MODE]==1 && take.count?take.p[take.count-1].ms:60000;
    cv_rect(6,124,228,4,TW_BOX);
    if(recording || ctrl[MODE])cv_rect(6,124,(int)(228*(elapsed>(uint32_t)dur?(uint32_t)dur:elapsed)/dur),4,recording?TW_B:TW_C);
    }
    cv_blit(0,0);
    cv_begin(240,104,TW_BG);
    if(msg && (int32_t)(msg_until-plat_ms())>0)tw_text(120,1,msg,1,TW_B);
    else if(page==0){
        cv_text(6,2,&FONT_XS,"WX:",TW_DIM);
        cv_text(34,2,&FONT_XS,weather_label(),TW_C);
        tw_text(198,2,sky_full?"ALL BODIES":"PLAYABLE",0,TW_B);
    }else{
        cv_text(6,2,&FONT_XS,colors[ctrl[COLOR]],TW_TX);
        tw_num(buf,ctrl[NOISE],0);cv_text(49,2,&FONT_XS,buf,TW_TX);
        tw_text(119,2,ctrl[DEPTH]?"LFO ON":"LFO OFF",0,TW_DIM);
        tw_text(200,2,modes[ctrl[MODE]],0,TW_B);
    }
    for(int j=0;j<4;j++){
        int k=p*4+j,v=ctrl[k],x=30+j*60;
        const char *s=buf;
        if(k>=TW_A && k!=TW_S)tw_num(buf,twrate(v),2);
        else if(k==COLOR)s=colors[v];
        else if(k==SHAPE)tw_num(buf,v,0);
        else if(k==DEST)s=targets[v];
        else if(k==MODE)s=v==0?"Free":v==1?"Take":v==2?"7.83":v==3?"Beat":v==4?"Center":"Lanes";
        else if(k==REPEAT)s=v?"On":"Off";
        else tw_num(buf,k==RATE?twrate(v):v,k<2||k==RATE?2:0);
        tw_text(x,24,page==0 && j<2?(j?"BEAT Hz":"C Hz"):labels[k],0,page==3?eg_ink[j]:TW_DIM);
        if(k==CENTER||k==BEAT||k==RATE)tw_pitch(x,43,s,10*(k==RATE?twrate(v):v),58,TW_TX,k==BEAT?TW_B:TW_C);
        else tw_text(x,page==3?40:43,s,page==3,TW_TX);
        cv_rect(x-22,63,44,4,TW_BOX);
        cv_rect(x-22,63,44*(v-lower[k])/(upper[k]-lower[k]),4,page==3?eg_ink[j]:(j==1?TW_B:TW_C));
    }
    cv_rect(6,77,228,1,TW_BOX);
    if(page==2){char pull[16]="ALGO PULL ";tw_num(pull+10,tw_harmony_pull,0);int n=0;while(pull[n])n++;pull[n++]='%';pull[n]=0;tw_text(120,84,pull,0,TW_C);}
    else tw_text(120,84,page==3?"ENV  /  BACK     FX  /  MUTE":p==1?"PRESETS CLASSIC / OCEAN":page==2?"EDIT / LANES   PLAY / STOP":"PRESETS SKY   ALGO WEATHER",0,TW_DIM);
    cv_blit(0,136);
    plat_leds((running<<B_PLAY)|((!!recording)<<B_REC)|((p==1)<<B_LFO)|((page==2)<<B_SEQ)|((page==3)<<B_ENV),0);
}
void app_frame(void){tw_input();uint32_t now=plat_ms();if(now-last_draw>=48){last_draw=now;tw_draw();}}
void app_input_only(void){tw_input();}
void app_say(const char *a,const char *b){(void)b;static char text[24];int i=0;while(a&&a[i]&&i<23){text[i]=a[i];i++;}text[i]=0;note_tw(text);}
void app_ui_init(void){tw_draw();}
#ifdef PLAT_HOST
void app_host_reboot(void){app_panic();}
int app_expect(const char *name,int *got){
    if(!strcmp(name,"stage"))*got=tw_stage;
    else if(!strcmp(name,"morph"))*got=ctrl[SHAPE];
    else if(!strcmp(name,"playing"))*got=running;
    else if(!strcmp(name,"page"))*got=page;
    else if(!strcmp(name,"mode"))*got=ctrl[MODE];
    else if(!strcmp(name,"center"))*got=ctrl[CENTER];
    else if(!strcmp(name,"beat"))*got=ctrl[BEAT];
    else if(!strcmp(name,"recording"))*got=recording;
    else if(!strcmp(name,"saved"))*got=!dirty && take.count>0;
    else if(!strcmp(name,"noise"))*got=ctrl[COLOR];
    else if(!strcmp(name,"lanes_enabled"))*got=(int)lanes.enabled;
    else if(!strcmp(name,"lane"))*got=lane_sel;
    else if(!strcmp(name,"step"))*got=lane_step;
    else if(!strcmp(name,"seconds"))*got=lanes.seconds;
    else if(!strcmp(name,"minutes_mode"))*got=lanes.reserved;
    else if(!strcmp(name,"steps_count"))*got=lanes.count[lane_sel];
    else if(!strcmp(name,"lane_point"))*got=lanes.value[lane_sel][lane_step];
    else if(!strcmp(name,"all_arm"))*got=lane_all;
    else if(!strcmp(name,"lanes_saved"))*got=!lane_dirty && lanes.enabled!=0;
    else if(!strcmp(name,"lane_live"))*got=lane_value(lane_sel);
    else if(!strcmp(name,"lane_linear"))*got=!!(lanes.linear&(1u<<lane_sel));
    else if(!strcmp(name,"lane_curve"))*got=lane_curve(lane_sel);
    else if(!strcmp(name,"lane_arm"))*got=(int)lane_arm;
    else if(!strcmp(name,"step_mask"))*got=(int)lanes.steps[lane_sel][lane_step/LANE_BANK];
    else if(!strcmp(name,"lane_bank"))*got=lane_step/LANE_BANK;
    else if(!strcmp(name,"step_on"))*got=lane_on(lane_sel,lane_step);
    else return 0;
    return 1;
}
#endif
