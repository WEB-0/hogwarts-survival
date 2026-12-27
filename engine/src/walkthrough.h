#pragma once
// Deterministic gamepad replay. Movement, stairs, attacks and damage go through the public simulation API.
struct Route{
 int leg=0,last=-1,mask=0,freeze=0;
 float hold=0;
 V target(){static V waypoints[]={{0,-60.2},{0,-64},{13.47,-64},{13.47,-77.45},{0,-77.45},{0,-33.5},{0,-33.5}};return waypoints[leg];}
 void run(Game&g,bool record){
   if(g.pending>0){

     freeze=0;
     for(int i:{2,1,0,3,6,4,7,5})for(int j=0;j<3;j++)if(g.choices[j]==i){take_skill(&g,j);return;}
   }
   if(g.mode!=LIVE)return;
   for(int i=0;i<4&&g.mode==LIVE;i++){
      if(last!=g.zone){
        fprintf(stderr,"%.3f s zone %d  %.2f, %.2f, %.2f  stair=%d  turns=%.2f  kills=%d\n",g.time,g.zone,g.pos.x,g.pos.y,g.ground,g.stair,g.swing,g.kills);
        last=g.zone;mask|=1<<g.zone;
      }
      int action=0;auto pos=target();
      float d=hypotf(pos.x-g.pos.x,pos.y-g.pos.y);
      if(leg<6&&leg!=1&&d<.58f){
        ++leg;if(leg==1)action|=4;
        pos=target();
      }
      if(leg==1&&g.swing==1)leg=2;
      float angle=atan2f(pos.x-g.pos.x,pos.y-g.pos.y);
      float look=angle+.082f*sinf(g.time*2.21f);
      float pitch=.117f;
      if(leg==1){
         float theta=g.swing*g.swing*(3-2*g.swing)*kPi*.5f;
         angle=kPi-theta;
         look=angle+.641f*sinf(g.swing*kPi);
         pitch=.105f+.181f*sinf(g.swing*kPi);
      }
      if(leg==2)pitch=.014;
      if(leg==3)pitch=.037;
      if(leg==4)pitch=.084;
      if(leg==5)pitch=.1+.173*expf(-sq((g.pos.y+74)*.31f));
      if(leg==6){look=.461f*sinf(hold*1.36f);hold+=1.f/120;pitch=.223f;}
      g.yaw+=clamp(remainderf(look-g.yaw,tau)*.052f,-.021f,.021f);
      g.pitch+=(pitch-g.pitch)*.032;
      float pace=leg==1?.279f:leg==6?0.f:1.f;
      if(g.time>14.92f&&g.time<14.98f)action|=2;
      step_game(&g,1.f/120,sinf(angle-g.yaw)*pace,cosf(angle-g.yaw)*pace,action);
   }
 }
 void report(const Game&g){
   fprintf(stderr,"End leg=%d, mask=%d, hp=%.2f, mode=%d, kills=%d\n",leg,mask,g.hp,g.mode,g.kills);
   if(leg!=6||g.zone!=6||g.kills<=0||g.layer!=2||(mask&79)!=79)abort();
 }
};

// A continuous input replay from the Great Hall through the west gate, to the
// pier, then along the shore. All movement, targeting and level-ups use game code.
struct Voyage {
 int leg=0,last=-1,visited=0,freeze=0,telegraphs=0;
 bool seen=false;
 void run(Game &g){
    if(g.pending>0){

       freeze=0;
       for(int i:{2,1,0,3,6,5,4,7})for(int j=0;j<3;j++)if(g.choices[j]==i){take_skill(&g,j);return;}
    }
    if(g.mode!=LIVE)return;
    V points[]={{0,-35},{-46,-35},{-91,-35},{-128,-35},{-159,-35},{-129,-35},{-129,-64},{-91,-64},{-91,-35},{-45,-35}};
    for(int f=0;f<4&&g.mode==LIVE;f++){
       if(g.zone!=last){
          fprintf(stderr,"lake %.2f region %d pos %.2f %.2f z %.2f kills %d\n",g.time,g.zone,g.pos.x,g.pos.y,g.ground,g.kills);
          visited|=1<<g.zone;last=g.zone;
       }
       if(g.duel[0].windup>0&&!seen){telegraphs++;seen=true;}
       if(g.duel[0].windup==0)seen=false;
       auto d=[&](){return hypotf(points[leg].x-g.pos.x,points[leg].y-g.pos.y);};
       if(leg<9&&d()<.56&&(leg!=4||g.time>34.f))leg++;
       float angle=atan2f(points[leg].x-g.pos.x,points[leg].y-g.pos.y);
       float pitch=.06,look=angle+.037f*sinf(g.time*.93f);
       float pace=1;
       if(leg==0)look=kPi+.7f*clamp(1.f-d()/3.7f,0.f,1.f);
       if(leg==1||leg==2){look+=.48f*sinf((g.pos.x+28)*.13f)*clamp((-g.pos.x-25)/12.f,0.f,1.f);pitch=.133;}
       if(leg==2||leg==3){
          pitch=.154-.354*clamp((-g.pos.x-58)/8.f,0.f,1.f)+.225*clamp((-g.pos.x-112)/8.f,0.f,1.f);
          if(leg==3)look+=1.06*expf(-sq((g.pos.x+92)*.18f));
       }
       if(leg==4){
          pitch=.079;
          if(g.pos.x< -155){
             look=-kPi*.5f+3.14f*clamp((g.time-30.28f)*.39f,0.f,1.f);
             pitch=.063+.258*clamp((g.time-31)*.61f,0.f,1.f);
          }
          if(d()<.61)pace=0;
       }
       if(leg==5){look=kPi*.5f;pitch=.281;}
       if(leg==6){look=2.42;pitch=.113;}
       if(leg>=7)pitch=.247;
       if(g.duel[0].boss>=0){
          auto &b=g.enemy[g.duel[0].boss];float bx=b.p.x-g.pos.x,by=b.p.y-g.pos.y;
          look=atan2f(bx,by);pitch=clamp(atan2f(b.z-g.ground-1.7f,hypotf(bx,by)),.03f,.361f);
       }
       g.yaw+=clamp(remainderf(look-g.yaw,tau)*.053f,-.024f,.024f);
       g.pitch+=(pitch-g.pitch)*.036;
       int button=(g.duel[0].boss>=0&&g.duel[0].windup>.31f&&g.duel[0].windup<.57f)?2:0;
       step_game(&g,1.f/120,sinf(angle-g.yaw)*pace,cosf(angle-g.yaw)*pace,button);
    }
 }
 void report(const Game&g){
    fprintf(stderr,"Journey leg %d visits %x, hp %.2f, mode %d, kills %d, bosses %d, warnings %d\n",leg,visited,g.hp,g.mode,g.kills,g.encounters,telegraphs);
    if((visited&0x783)!=0x783||leg<6||g.kills<6||g.mode==LOST||telegraphs==0)abort();
 }
};

// Play a fresh exploration run with ordinary inputs. The video starts as we
// approach the last locked gate after earning experience in the courtyard.
struct FlightRun {
 int leg=0,frame=-1,wait=0,seen=0,prev=0;
 float timer=0;
 bool log=false;
 void run(Game&g){
    if(leg>=4)frame++;
    if(g.pending>0&&++wait>11){
        wait=0;
        int pick=-1;
        for(int v:{2,1,0,3,6,5,4,7})for(int k=0;k<3;k++)if(pick<0&&v==g.choices[k])pick=k;
        if(pick>=0)take_skill(&g,pick);
    }
    if(g.mode!=LIVE)return;
    auto to=[&](V p){return atan2f(p.x-g.pos.x,p.y-g.pos.y);};
    auto dist=[&](V p){return hypotf(p.x-g.pos.x,p.y-g.pos.y);};
    V path[]={{0,-35},{-46,-35},{-46,-35},{-46,-16},{-68,6.3},{-70.97,7.41},
     {-72,8},{-72,73},{-92,97},{-196,36},{-218,-74},{-176,-192},{-22,-272},{164,-246},{232,-89},{176,80},{-12,146},{-72,75},{-72,71}};
    for(int i=0;i<4&&g.mode==LIVE;i++){
      if(g.duel[0].boss>=0&&g.duel[1].boss>=0)seen|=1;
      if(g.flying)seen|=2;
      if(g.zone==14)seen|=4;
      if(g.zone==15)seen|=8;
      if(g.zone==16)seen|=16;
      if(g.duel[0].phase==3&&g.duel[0].boss>=0)seen|=32;
      V p=path[leg];
      float d=dist(p),ang=to(p),look=ang,pitch=.086f,pace=1;
      int button=g.shock<=0&&g.time>9?2:0;
      timer+=1.f/120;
      bool next=d<.47;
      if(leg==2){
         float a=g.time*.59;
         p={-46.f+6.1f*sinf(a),-35.f+6.2f*cosf(a)};
         ang=to(p);look=a;next=g.level>=9&&g.xp>=g.need*.39;
      }
      if(leg==4){look=ang+.13*sinf(timer*1.3);pitch=.139-.297f*clamp((7-d)/5.f,0.f,1.f);}
      if(leg==5){
         pace=clamp(d*.7f,0.f,1.f);look=.03;pitch=-.218;next=timer>2.5&&broom_status(&g)==1;
      }
      if(leg==6){
          look=0;pace=0;pitch=-.31;next=g.flying&&g.ground>20;
          if(!g.flying)button|=8;
      }
      if(leg>=6){
         float altitude[]={0,0,0,0,0,0,26,32,44,52,5,28,76,85,67,88,101,41,2};
         float difference=altitude[leg]-g.ground-.141*g.vz;
         if(difference>.32)button|=16;
         if(difference<-.32)button|=32;
         if(leg>=7){
            pace=clamp(d*.12f,.12f,.74f);
            next=d<3.8;
            V castle={20,-60};
            if(leg>=8&&leg<=16){
                look=to(castle);pitch=atan2f(26-g.ground,dist(castle));
            }
            if(leg==7){look=.12*sinf(timer);pitch=-.42;next=d<2.7;}
            if(leg==8){look=to(castle);pitch=-.14;}
            if(leg>=17){look=to({-72,29});pitch=-.43;}
            if(leg==18){pace=clamp(d*.15f,0.f,.27f);next=false;pitch=.17;look=.32*sinf(timer*.66);if(broom_status(&g)==3)button|=8;}
         }
      }
      g.yaw+=clamp(remainderf(look-g.yaw,tau)*.044f,-.021f,.021f);
      g.pitch+=(pitch-g.pitch)*.031f;
      step_game(&g,1.f/120,pace*sinf(ang-g.yaw),pace*cosf(ang-g.yaw),button);
      if(next){leg++;timer=0;}
      if(log&&((leg!=prev)||(i==0&&frame>=0&&frame%120==0))){
         fprintf(stderr,"frame %d t %.1f leg %d Lv %d pos %.1f %.1f %.1f hp %.0f zone %d seen %d blocked %.1f\n",frame,g.time,leg,g.level,g.pos.x,g.pos.y,g.ground,g.hp,g.zone,seen,g.blocked);
         prev=leg;
      }
    }
 }
 void prepare(Game&g,unsigned seed){
    core_reset(&g,seed,false);
    for(int i=0;i<7200&&leg<4&&g.mode==LIVE;i++)run(g);
 }
 void report(const Game&g){
   fprintf(stderr,"Flight leg %d Lv %d hp %.1f, kills %d, events %d, mode %d, pos %.2f %.2f %.2f\n",leg,g.level,g.hp,g.kills,seen,g.mode,g.pos.x,g.pos.y,g.ground);
   if(leg!=18 || (seen&63)!=63 || g.mode!=LIVE || g.zone!=12 || g.flying || !g.owns || g.level<20)abort();
 }
};
