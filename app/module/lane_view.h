/* SPDX-License-Identifier: MPL-2.0 */
static const char *lane_format(char *buf,int l,int v){
    if(l==2)return colors[v];
    if(l==7)return targets[v];
    if(l==28)return v?"Ocean":"Classic";
    if(l==5||l==10||l==11||l==13||l==21||l==24||l==25||l==27)tw_num(buf,twrate(v),2);
    else tw_num(buf,v,l<2?2:0);
    return buf;
}
static void lane_draw(void){
    char num[16],val[16];int l=lane_sel;uint32_t bit=1u<<l;
    int active=!!(lanes.enabled&bit),curve=lane_curve(l),n=lanes.count[l];
    static const char *const names[]={"SQUARE","LINE","ROUND"};
    int bank=lane_step/LANE_BANK,first=bank*LANE_BANK;
    int visible=twlim(n-first,1,LANE_BANK),pages=(n+15)/16;
    uint32_t dur=lane_duration(),begin=(uint32_t)first*dur/(uint32_t)n,finish=(uint32_t)(first+visible)*dur/(uint32_t)n;
    cv_begin(240,136,TW_BG);
    cv_text(6,5,&FONT_B,"AUTO LANES",TW_TX);
    cv_rect(174,4,60,21,recording?TW_B:running?TW_C:TW_BOX);
    tw_text(204,6,recording?"REC":running?"PLAY":"STOP",1,running?TW_BG:TW_TX);
    cv_text(7,29,&FONT_S,lane_names[l],TW_C);
    tw_text(205,30,names[curve],0,active?TW_B:TW_DIM);
    char pagebuf[8]={'P',(char)('1'+bank),'/',(char)('0'+pages),0};tw_text(151,30,pagebuf,0,active?TW_TX:TW_DIM);
    cv_rect(6,48,228,76,TW_BOX);
    for(int j=0;j<4;j++)cv_rect(8,50+j*22,224,1,TW_BG);
    for(int j=0;j<visible;j++){
        int s=first+j,x=9+j*224/visible,w=(j+1)*224/visible-j*224/visible;
        int y=118-64*(lanes.value[l][s]-lane_min(l))/(lane_max(l)-lane_min(l));
        cv_rect(x,49,1,74,TW_BG);
        if(lane_on(l,s)){
            cv_rect(x+1,y,w-3,120-y,s==lane_step?RGB(111,83,60):RGB(37,76,80));
        }else{
            cv_rect(x+1,116,w-3,4,RGB(56,74,89));
            cv_rect(x+3,111,w-7,1,TW_DIM);
        }
    }
    /* Full-width zoom of the selected 16-step bank. Actual curve and
       playhead are evaluated at its corresponding time interval. */
    if(lane_any(l)){
        int last=118;
        for(int x=0;x<224;x++){
            uint32_t t=begin+(uint32_t)x*(finish-begin)/224u;
            int v=lane_at(l,t);
            int y=118-64*(v-lane_min(l))/(lane_max(l)-lane_min(l));
            if(!x)last=y;
            int lo=y<last?y:last,hi=y>last?y:last;
            cv_rect(9+x,lo,1,hi-lo+2,active?TW_C:TW_DIM);
            last=y;
        }
        for(int j=0;j<visible;j++)if(lane_on(l,first+j)){
            int s=first+j,y=118-64*(lanes.value[l][s]-lane_min(l))/(lane_max(l)-lane_min(l));
            cv_rect(8+j*224/visible,y-2,4,5,s==lane_step?TW_B:TW_TX);
        }
    }
    int local=lane_step-first;
    cv_rect(9+local*224/visible,125,(local+1)*224/visible-local*224/visible-1,3,TW_B);
    if(running && ctrl[MODE]==5 && elapsed>=begin && elapsed<=finish){
        int pos=9+(int)(224u*(elapsed-begin)/(finish-begin));cv_rect(pos>232?232:pos,48,2,76,TW_TX);
    }
    cv_blit(0,0);
    cv_begin(240,104,TW_BG);
    if(msg && (int32_t)(msg_until-plat_ms())>0)tw_text(120,1,msg,1,TW_B);
    else{
        cv_text(6,3,&FONT_XS,lane_all?"ARM ALL":"ARM ONE",TW_B);
        tw_text(125,3,ctrl[REPEAT]?"LOOP":"ONCE",0,TW_DIM);
        tw_text(205,3,lane_dirty?"UNSAVED":"SAVED",0,TW_DIM);
    }
    const char *labs[]={"K1 LANE","K2 STEP","K3 VALUE",lanes.reserved?"K4 MIN":"K4 SEC"};
    for(int j=0;j<4;j++)tw_text(30+60*j,23,labs[j],0,TW_DIM);
    tw_num(num,l+1,0);tw_text(30,40,num,1,TW_TX);
    tw_num(num,lane_step+1,0);int p=0;while(num[p])p++;num[p++]='/';tw_num(num+p,n,0);tw_text(90,40,num,1,lane_on(l,lane_step)?TW_TX:TW_DIM);
    const char *formatted=lane_format(val,l,lanes.value[l][lane_step]);
    if(l<2||l==5||l==21)tw_pitch(150,41,formatted,10*(l<2?lanes.value[l][lane_step]:twrate(lanes.value[l][lane_step])),58,TW_TX,TW_C);
    else tw_text(150,41,formatted,0,TW_TX);
    if(lanes.reserved&&lanes.seconds%60)tw_num(num,(lanes.seconds*100u+30u)/60u,2);else tw_num(num,lanes.reserved?lanes.seconds/60:lanes.seconds,0);tw_text(210,40,num,1,TW_TX);
    cv_rect(6,63,228,1,TW_BOX);
    tw_text(120,70,"BLACK 1-4 PAGE  5-7 16/32/64",0,TW_DIM);
    tw_text(120,86,"HOLD WHITE ON/OFF  SEL+K3 FINE",0,TW_DIM);
    cv_blit(0,136);
    static const uint8_t white[]=PLAT_WHITE_KEYS,black[]=PLAT_BLACK_KEYS;
    uint32_t lit=0,dim=0;
    int playstep=running&&ctrl[MODE]==5?lane_position(l,elapsed):-1;
    for(int j=0;j<visible;j++)if(lane_on(l,first+j)){
        if(first+j==lane_step||first+j==playstep)lit|=1u<<white[j];
        else dim|=1u<<white[j];
    }
    for(int b=0;b<pages;b++)if(b==bank)lit|=1u<<black[b];else dim|=1u<<black[b];
    for(int b=0;b<3;b++)if(n==(16<<b))lit|=1u<<black[4+b];else dim|=1u<<black[4+b];
    plat_lights(((!!running)<<B_PLAY)|((!!recording)<<B_REC)|(1u<<B_EDIT),lit,0,dim,2);
}
