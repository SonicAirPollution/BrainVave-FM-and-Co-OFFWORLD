/* SPDX-License-Identifier: MPL-2.0
 * Twinwave 0.3. Presentation only. All times use twrate's hundredths.
 * Piecewise interpolation in 1/256 pixel units keeps early edits visible. */
static const uint16_t eg_ink[4]={TW_C,TW_B,RGB(132,193,255),RGB(245,148,207)};
static int eg_span(int ticks){
    static const int t[]={1,5,10,25,50,100,200,500,1000};
    static const int px[]={16,20,24,30,36,42,48,54,60};
    int j=1;
    while(j<8 && ticks>t[j])j++;
    return px[j-1]*256+(px[j]-px[j-1])*256*(ticks-t[j-1])/(t[j]-t[j-1]);
}
static void eg_chart(int rain_page){
    static const char *names[]={"Ready","Attack","Decay","Sustain","Release","Mute"};
    static const char *letters[]={"A","D","S","R"};
    int stage=rain_page?rain_stage:tw_stage;int base=rain_page?RAIN_A:TW_A;
    int x[5]={10*256,0,0,0,230*256};
    x[1]=x[0]+eg_span(twrate(ctrl[base]));
    x[2]=x[1]+eg_span(twrate(ctrl[base+1]));
    x[3]=x[4]-eg_span(twrate(ctrl[base+3]));
    int sy=97*256-43*256*ctrl[base+2]/100;
    int y[5]={97*256,54*256,sy,sy,97*256};
    cv_rect(4,30,232,88,TW_BOX);
    cv_text(10,32,&FONT_XS,names[stage],TW_TX);
    cv_rect(85,36,143,5,TW_BG);
    int m=(rain_page?rain_meter:tw_meter)*143/100;
    if(m>0)cv_rect(85,36,m,5,stage>=1&&stage<=4?eg_ink[stage-1]:TW_C);
    for(int col=10;col<=230;col+=5)cv_rect(col,76,1,1,TW_DIM);
    for(int k=0;k<4;k++){
        int left=(x[k]+128)/256,right=(x[k+1]+128)/256;
        int last=(y[k]+128)/256;
        uint16_t color=eg_ink[k];
        for(int col=left;col<right;col++){
            int u=col*256-x[k];
            if(u<0)u=0;
            int yy=(y[k]+(y[k+1]-y[k])*u/(x[k+1]-x[k])+128)/256;
            int lo=yy<last?yy:last,hi=yy>last?yy:last;
            cv_rect(col,lo-1,1,hi-lo+2,color);
            last=yy;
        }
        int end=(y[k+1]+128)/256;
        int lo=last<end?last:end,hi=last>end?last:end;
        cv_rect(right,lo-1,1,hi-lo+2,color);
        cv_rect(left+1,101,right-left-2,2,color);
        if(stage==k+1)cv_rect(left+1,104,right-left-2,13,color);
        tw_text((left+right)/2,104,letters[k],0,stage==k+1?TW_BG:color);
    }
    for(int k=1;k<=3;k++){
        int col=(x[k]+128)/256,row=(y[k]+128)/256;
        for(int v=49;v<100;v+=4)if(v<row-3||v>row+3)cv_rect(col,v,1,1,TW_DIM);
        cv_rect(col-2,row-2,5,5,TW_TX);
        cv_rect(col-1,row-1,3,3,TW_BG);
    }
}
