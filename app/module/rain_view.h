/* SPDX-License-Identifier: MPL-2.0 */
static const char *const wind_names[]={"Breeze","Gust","Turbulence","Squall"};
static void rain_draw(void){
    TwVisual v=brain_visual();char buf[16];int wind_page=page==6,env_page=page==7;
    const char *status=recording?"REC":running?"PLAY":rain_stage==TW_RELEASE?"TAIL":"STOP";
    cv_begin(240,136,TW_BG);
    cv_text(6,5,&FONT_B,wind_page?"WIND LFO":env_page?"RAIN ENVELOPE":"RAINMAKER",TW_TX);
    cv_rect(174,4,60,21,recording?TW_B:running?TW_C:TW_BOX);tw_text(204,6,status,1,running?TW_BG:TW_TX);
    if(env_page)eg_chart(1);
    else if(wind_page){
        cv_rect(4,30,232,92,TW_BOX);
        int shape=ctrl[WIND_SHAPE],bank=(shape+50)/100;
        tw_text(120,32,wind_names[bank],0,TW_C);
        for(int i=0;i<220;i++){
            uint32_t ph=(uint32_t)i*19522579u;
            float w=wind_wave((float)shape,ph);
            int y=79-(int)(30*w);cv_rect(10+i,y,1,2,TW_C);
        }
        cv_rect(10,79,220,1,TW_DIM);
        if(v.rain_mix>0&&v.rain_env>0){
            int x=10+(int)((v.wind_phase>>16)*220u/65536u);
            cv_rect(x,49,1,61,TW_B);
            int g=120+(int)(v.wind*100.0f);cv_rect(g,113,3,5,TW_B);
        }
    }else{
        static uint32_t prev[2];static int hist[12],ttl[12];
        uint32_t hits=(v.hits[0]-prev[0])+(v.hits[1]-prev[1]);prev[0]=v.hits[0];prev[1]=v.hits[1];
        int active=v.rain_mix>0.00001f&&v.rain_env>0.00001f;
        cv_rect(4,30,232,92,TW_BOX);
        for(int j=0;j<12;j++){
            if(active&&hits){int slot=(int)((v.hits[0]+j*7u)%12u);hist[slot]=(int)((v.hits[0]+v.hits[1]+13u*j)%41u);ttl[slot]=4;if(--hits==0)break;}
        }
        for(int j=0;j<12;j++){
            if(!active)ttl[j]=0;
            if(!ttl[j])continue;
            int y=42+hist[j]+(4-ttl[j])*7;
            int x=16+19*j+(int)(v.rain_drift*6.0f);
            int rad=1+ctrl[RAIN_SIZE]/40;cv_disc(x,y,rad,TW_C);
            cv_rect(x,y-5-ctrl[RAIN_VEL]/20,1,4+ctrl[RAIN_VEL]/20,TW_DIM);ttl[j]--;
        }
        cv_rect(8,108,224,1,TW_DIM);
        cv_rect(8,113,224*rain_meter/100,4,TW_C);
    }
    cv_blit(0,0);cv_begin(240,104,TW_BG);
    const char *lab[4];int first;
    if(wind_page){lab[0]="DEPTH";lab[1]="HZ";lab[2]="MORPH";lab[3]="DIR";first=WIND_DEPTH;}
    else if(env_page){lab[0]="ATK s";lab[1]="DEC s";lab[2]="SUS %";lab[3]="REL s";first=RAIN_A;}
    else{lab[0]="LEVEL";lab[1]="DENSITY";lab[2]="SIZE";lab[3]="VELOCITY";first=RAIN_VOL;}
    if(!wind_page&&!env_page){
        cv_text(6,2,&FONT_XS,"BRIGHT",TW_DIM);tw_num(buf,ctrl[RAIN_BRIGHT],0);cv_text(54,2,&FONT_XS,buf,TW_C);
        cv_text(113,2,&FONT_XS,"TILT",TW_DIM);tw_num(buf,ctrl[RAIN_TILT],0);cv_text(151,2,&FONT_XS,buf,TW_C);
    }else tw_text(120,2,wind_page?"GUSTS  /  STEREO  /  TONE":"INDEPENDENT RAIN ADSR",0,TW_DIM);
    for(int j=0;j<4;j++){
        int k=first+j,x=30+j*60,val=ctrl[k];
        tw_text(x,24,lab[j],0,TW_DIM);
        if(k==WIND_RATE||(env_page&&j!=2))tw_num(buf,twrate(val),2);
        else tw_num(buf,val,0);
        if(k==WIND_RATE)tw_pitch(x,43,buf,10*twrate(val),58,TW_TX,TW_C);else tw_text(x,43,buf,1,TW_TX);cv_rect(x-22,63,44,4,TW_BOX);cv_rect(x-22,63,44*(val-lower[k])/(upper[k]-lower[k]),4,TW_C);
    }
    cv_rect(6,77,228,1,TW_BOX);
    tw_text(120,84,wind_page?"LFO BACK   ENV ENVELOPE":env_page?"ENV BACK   LFO WIND":"PRESET BRIGHT / ALGO TILT",0,TW_DIM);
    cv_blit(0,136);
    plat_leds((running<<B_PLAY)|((!!recording)<<B_REC)|(1u<<B_ARP)|((!!wind_page)<<B_LFO)|((!!env_page)<<B_ENV),0);
}
