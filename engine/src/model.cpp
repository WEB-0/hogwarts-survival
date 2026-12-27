#include "model.h"
#include "curses.h"
#include "nimbus.h"
#include "mantle.h"
#include "relic.h"
#include "lightpath.h"
#include "hart.h"
void Art::forge(){relic::build(held);antlerIndex=hart::sculpt().index;}
void Art::wand(const Game&g,float now,const State&s){
 float run=g.flying?0:min(1.f,len(g.vel)*.18f),force=s.fx.w;
 float sx=sinf(g.walk)*.012f*run,sy=.004f*sinf(2.18f*now)+.008f*run*cosf(2*g.walk);
 float age=g.nova>0?g.stag.age:0;
 float draw=hart::ease((age-.105f)/.54f)*(1-hart::ease((age-1.09f)/.73f));
 float lift=sinf(kPi*hart::ease(age/.38f));
 P grip=vec(.241f+sx+.047f*draw,.589f-.026f*force-.055f*draw,-.136f+sy+.013f*force-.035f*draw);
 P U=normalize(vec(-.347f-.093f*force+.318f*draw,.84f,.227f+.123f*force+.086f*lift-.139f*draw));
 P V0=normalize(cross(U,Z)),W=cross(V0,U);
 float bank=-.237f+.068f*sinf(now*1.4f)+force*.167f;
 P V=V0*cosf(bank)+W*sinf(bank),H=cross(V,U);
 body.basis(eye,rt,fw,vt);
 float scale=.00151f;
 rig[0]=make_float4(body.pt(grip),1);
 rig[1]=make_float4(body.dir(V*scale),0);
 rig[2]=make_float4(body.dir(U*scale),0);
 rig[3]=make_float4(body.dir(H*scale),0);
 tip=body.pt(grip+U*(420*scale));body.basis();
 glow(tip,.049f+.131f*force,cyan*(.19f+force*.53f));glow(tip,.014f+.018f*force,vec(.74,1.1,1.4));
 for(int j=0;j<(force>.05?6:0);j++){
   float a=j*2.4f+now*(j%2?2:-1.5f);
   P p=tip+rt*(.032f*cosf(a))+vt*(.033f*sinf(a))+.04f*fw*sinf(j+3*now);
   glow(p,.011,cyan*(.21+.21*sinf(3.7f*now+j)));
 }
}
void Art::fill(const Game&g,float t,State&s){
 shadowCount=0;spirit.v.clear();body.v.clear();fx.v.clear();orbs.clear();
 eye=s.play.eye.xyz;fw=s.play.axis.xyz;rt=s.play.r.xyz;vt=s.play.u.xyz;
 if(g.mode==TITLE){
   wraith(eye+fw*5.83f+rt*2.51f+vt*(.29f+.136f*sinf(t)),t,0,1.23,0.,1.33);
   for(int j=0;j<3;j++){
     P p=eye+fw*(11.f+j*3.5)+rt*(sinf(j*2.36f+t*.157f)*4.8f-1.25f)+vt*(1.36f+sin(j+1.6*t)*1.28);
     wraith(p,t,0,j*3.2f,0.,.97);
   }
   tip=eye-up(10);
 }else{
   wand(g,t,s);if(g.nova>0)hart::draw(*this,g,s);nimbus::scene(*this,g,t);waylight::draw(*this,g,t);
   for(auto& e:g.vanishing)if(e.hit>0){
      bool banished=e.fear>0;
      float amount=clamp(1.f-e.hit/(banished?.84f:.44f),.002f,1.f);
      P p=point(e.p,e.z);
      if(banished)p+=point(e.flee,0)*(3.49f*amount);
      P away=p-eye;float d=dot(away,fw);
      if(d<.04||fabsf(dot(rt,away))>d*s.play.axis.w/s.play.eye.w+3.15f)continue;
      float scale=e.kind==4?2.17f:e.kind==3?1.77f:e.kind==1?.83f:e.kind==2?1.19f:1.f;
      p+=normalize(away)*(.44f*amount)+Z*(.56f*amount*amount);
      if(banished)hart::recoil(*this,p,e,amount,scale);
      wraith(p,t,e.kind,e.phase,banished?-.001f-.999f*sq(amount):-amount,scale*(1-.14f*amount));
   }
   for(auto&e:g.enemy){
     if(e.hp<=0)continue;
     P p=point(e.p,e.z);float depth=dot(fw,p-eye);
     if(depth<-1.8||fabsf(dot(rt,p-eye))>depth*s.play.axis.w/s.play.eye.w+4.2)continue;
     float scale=(e.kind==4?2.17f:e.kind==3?1.77f:e.kind==1?.83f:e.kind==2?1.19f:1.f)*min(1.f,.1f+e.age*2.53f);
     if(e.fear>0)hart::recoil(*this,p,e,1-e.fear/(e.kind>=3?.46f:1.42f),scale);
     wraith(p,t,e.kind,e.phase,e.hit/.16f,scale);
     if(e.kind>=3){
        int id=g.duel[0].boss==int(&e-g.enemy)?0:1;const auto& attack=g.duel[id];int stage=attack.phase;
        P hue=stage==3?vec(3.68,.68,.07):stage==0?vec(1.14,.15,2.16):stage==1?vec(.058,1.38,2.7):vec(2.05,.29,.089);
        for(int i=0;i<35;i++){
           float a=i*2.39996+t*(i%2?1:-1),u=i/34.f;
           P v=p+rot(a)*(1.09+.42*sinf(4*u+t))+Z*(u*3.61-1.9);
           glow(v,.181,hue*.39);arc(v,v+Z*.103+rot(a+1.57)*.11,.015,hue*.67);
        }
        if(stage==3){
           for(int j=0;j<13;j++){
              float a=t*.65+j*tau/13;
              P v=p+rot(a)*1.6+Z*(1.32+.12*cosf(3*a+2*t));
              P h=v+rot(a)*.43+Z*(.6+.39*dice(j+61));
              body.cone(v,h,.099,0,brass,15,6);
              glow(h,.44,hue*.73);arc(v,h,.027,hue);
           }
           fx.ring(p+Z*1.32,X*1.61,Y*1.61,.046,hue,LUMEN);
        }
        glow(p+Z*.9,3.37,hue*(.062+.1*attack.windup));
     }
     if(e.age<.75)glow(p,1.32f,vec(.18,.53,.86)*(.75-e.age));
     if(e.hit>0)glow(p,.94,cyan*e.hit*2.f);
   }
 }
 s.tip=make_float4(tip,g.nova); // w: remaining ward lifetime in seconds
 for(F lamp:beacons){
    P p=lamp.xyz;
    if(dot(fw,p-eye)<0||length(p-eye)>53)continue;
    float f=.15f+.019f*sin(t*11.4+p.y*23);
    glow(p,lamp.w*2.83,fire*f);glow(p,lamp.w*.77,fire*.273);
 }
 for(P p:candles){
    float d=dot(p-eye,fw);if(d<.1)continue;
    float scale=.84f+.143f*sinf(p.x*87+11*t+p.y);
    glow(p,.61f*scale,fire*.16);glow(p,.157f*scale,fire*.41);
 }
 for(int side:{-1,1}){
   for(int j=0;j<10;j++){
     P p=vec(side*8.77,(j-4.5f)*5.7f,4.71);
     glow(p,3.14,fire*(.29+.028*sinf(t*11+j)));glow(p,1.22,fire*.23);
   }
   for(float y:{-11.4f,11.4f})glow(vec(8.77*side,y,.79),3.05,fire*.3);
 }
 for(auto& gem:g.drops)if(gem.worth>0){
    P p=point(gem.p,gem.z+.39f+.13f*sinf(4*t+gem.p.x));float k=gem.worth>1?.18f:.104f;
    P col=gem.worth>1?fire:aqua;
    body.cone(p-up(k*1.42),p,k*.2,k,col,LUMEN,5);body.cone(p,p+up(k*1.57),k,0,col*1.64,LUMEN,5);
    glow(p,k*6,col*.32);
 }
 for(auto& ray:g.rays)if(ray.life>0){
    P a=ray.h1< -500?tip:point(ray.from,ray.h1),b=point(ray.to,ray.h2);
    float f=ray.life/.209f; bool behind=dot(fw,b-eye)<.44f; if(behind)f*=.288f;
    glow(b,1.28f,cyan*f*.61);glow(b,.37f,cyan*f*2.4);
    P mid=lerp(a,b,.5);
    if(ray.h1< -500)mid+=fw*1.231;
    for(int j=0;j<3;j++){
      P last=a;
      for(int i=1;i<=25;i++){
        float u=i/25.f,tw=ray.phase+j*3.2f-u*12+t*21.f;
        float spread=sinf(u*kPi)*(j?.117f:.038f);
        P q=lerp(lerp(a,mid,u),lerp(mid,b,u),u)+spread*(rt*(cosf(tw)+.39f*sinf(5*tw))+vt*(sinf(tw)+.26f*sinf(tw*3)));
        float k=(.0055+.024*u)*(.37f+.63f*f);
        arc(last,q,k*(j?.22:1.),(j?cyan:vec(2.3,6.,9.))*f);if(!j){glow(q,k*13,cyan*.105*f);}
        last=q;
      }
    }
 }
 for(const auto& h:g.duel)curses(*this,g,h,t);
 for(auto& sp:g.sparks)if(sp.ttl>0){
   float f=sp.ttl/sp.start;P p=point(sp.p,sp.z);
   P col=(sp.kind==2?fire:sp.kind==1?vec(.43,1.85,2.8):cyan)*f;
   arc(p,p-point(sp.v,sp.vz)*.036,.012f+.013f*f,col*1.4);glow(p,.165,col*.27f);
 }
}

#include "hall.h"
#include "castle.h"
#include "grounds.h"
void Art::place(){
 namespace a=architecture;
 a::seed=72659;a::tris.clear();a::flames.clear();a::feast();
 auto convert=[](const float* p){return vec(p[2],-p[0],p[1]-.01f);};
 auto&m=stage;
 for(auto& t:a::tris){
    P A=convert(t.p),B=convert(t.p+3),C=convert(t.p+6);
    if(t.mat==a::Floor && A.z<-.1)continue;
    m.tri(A,B,C,ivory,20+t.mat);
 }
 for(auto p:a::flames)candles.push_back(vec(p.z,-p.x,p.y));
 a::tris.clear();a::tris.shrink_to_fit();
 // Clustered columns and stone rib vaults on either side of the cleared aisle.
 for(float s:{-1.f,1.f})for(int j=-1;j<=1;j++){
   P p=vec(s*4.12,j*10.5,0);
   for(int h=0;h<15;h++){
     float r=h==0?.659:h==1?.56:h>12?.57:.419;
     m.cone(p+Z*(.544*h),p+Z*(.544*(h+1)),r,r,ivory,h==0?22:21,12);
   }
   for(int i=0;i<8;i++){
     P q=p+rot(tau*i/8)*.398;
     m.cone(q+Z*.81,q+Z*7.19,.083,.081,ivory,21,8);
     for(float h:{.79f,6.88f,7.11f})m.cone(q+Z*h,q+Z*(h+.12),.097,.119,ivory,22,8);
   }
   for(float h:{.13f,.57f,.66f,.99f,6.89f,7.17f,7.95f}){
      float r=h<.71f||h>7?.671:.551;
      m.cone(p+Z*h,p+Z*(h+.094),r,r+.042,ivory,22,12);
      m.cone(p+Z*(h+.094),p+Z*(h+.173),r+.042,r,ivory,21,12);
      m.cone(p+Z*(h+.114),p+Z*(h+.147),r+.056,r+.056,ivory,26,12);
   }
   for(P offset:{X*(-4.12*s),Y*5.25,-Y*5.25}){
      P edge=normalize(cross(Z,offset));
      auto arch=[&](float f){float a=f*1.233;return p+offset*((1-cosf(a))/.66876f)+Z*(7.83+5.34*sinf(a));};
      for(int k=0;k<28;k++){
        P a=arch(k/28.f),b=arch((k+1)/28.f);
        m.cone(a,b,.36,.36,ivory,20,8);
        for(float x:{-.22f,.22f}){
          P d=edge*x-Z*.21;
          m.cone(a+d,b+d,.112,.112,ivory,21,8);
          m.cone(a+d-Z*.096,b+d-Z*.096,.043,.043,ivory,26,6);
        }
      }
      if(offset.y!=0&&j*offset.y>0){
        P a=arch(1);
        m.cone(a,a+normalize(offset)*4+Z*3,.36,.26,ivory,20,8);
      }
   }
 }
 Castle(*this).build();indoor=stage.v.size();Grounds(*this).build();
}
