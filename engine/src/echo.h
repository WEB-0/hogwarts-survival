#pragma once
#import <AVFoundation/AVFoundation.h>
#include "world.h"
#include <random>
namespace echo {
int rate=24000;
// Short filtered noise transients, a pitched zap and room reflections. The score has a separate stereo player.
vector<float> effect(int i){
  float duration[]={.62,.76,.58,.48,2.79,1.24,.86,1.51,.34,1.64,16.};
  int n=rate*duration[i];vector<float> audio(n);
  std::mt19937 rng(51241+i);
  float h=0,l=0,deep=0,crackle=0;
  for(int j=0;j<n;j++){
    float t=j/float(rate),u=float(j)/n;
    float white=rng()/2147483648.f-1.f;
    h+=.43f*(white-h);l+=.095f*(white-l);deep+=.024f*(white-deep);
    float air=h-l,a=0;
    switch(i){
    case 0:a=(.59*air+.132*sin(68*t+22*(1-exp(-t*79)))+.071*sin(1973*t+5*sin(47*t)))*exp(-t*11);break;
    case 1:a=(1.1*deep+.27*air)*exp(-t*5.3);break;
    case 2:a=(.34*sin(267*t+13*(1-exp(-t*55)))+.93*l)*exp(-t*9.5);break;
    case 3:a=(.43*l+.61*air)*exp(-sq((u-.27)*6));break;
    case 4:{
      // A rush of air at the wand, followed by two receding pairs of
      // muffled hoof strikes. Their timing follows the animated gallop.
      a=(.36*sin(238*t+28*(1-exp(-t*36)))+1.17*l+.34*air)*exp(-t*3.3);
      a+=(.25*l+.13*air)*exp(-sq((t-.45f)*3.5f));
      a+=.31*deep*exp(-sq((t-1.54f)*2.6f));
      for(float beat:{.87f,.991f,1.58f,1.69f,2.17f,2.255f}){
         float z=t-beat;
         if(z<0 || z>.27f)continue;
         a+=exp(-.78f*beat)*(.206f*sin(447*z+6*(1-exp(-z*70)))*exp(-40*z)+(.64f*l+.17f*air)*exp(-69*z));
      }
      break;
    }
    case 5:a=(.14*sin(t*3611+211*t*t)+.38*l+.24*air)*exp(-t*3.25);break;
    case 6:a=(.13*sin(927*t+161*t*t)+.48*air)*exp(-t*9.2);break;
    case 7:a=(.19*sin(206*t+69*t*t)+1.43*deep)*exp(-t*2.9);break;
    case 8:a=.087*sin(t*6064+242*t*t)*exp(-t*21);break;
    case 9:a=(.18*sin(453*t-112*t*t)+1.32*deep)*exp(-t*2.8);break;
    case 10:
      if(rng()%4100==0)crackle=.2f+fabsf(white)*.74f;
      crackle*=.991;
      a=(.423*deep+.079*l+.098*crackle*air)*(.82+.18*sin(t*tau/8));break;
    }
    if(i!=10){
      if(j>2953)a+=audio[j-2953]*.26;
      if(j>5171)a+=audio[j-5171]*.197;
    }
    audio[j]=a*min(1.f,t*249.f)*min(1.f,(n-j)*.00087f);
  }
  // Set the gain on the wand and its reflections together.
  // Both live playback and recorded gameplay use these samples.
  // Tame stacking on kills and high-rank casts, with a soft roll-off
  // on repeated close transients. Leave pickup and warning cues distinct.
  constexpr float gain[]={.43f,.57f,.73f,.64f,.47f,.88f,1.f,.82f,1.f,.83f,1.f};
  float filtered=0;
  for(float &sample:audio){
     if(i<2 || i==4){
        filtered+=(sample-filtered)*.51f;
        sample=filtered;
     }
     sample*=gain[i];
  }
  return audio;
}
NSData* wav(const vector<float>&a){
   auto data=[NSMutableData dataWithLength:44+a.size()*2];
   unsigned char* b=(unsigned char*)data.mutableBytes;
   memcpy(b,"RIFF    WAVEfmt     ",20);memcpy(b+36,"data",4);
   auto put=[&](int off,int n){memcpy(b+off,&n,4);};
   put(4,36+a.size()*2);put(16,16);put(20,65537);put(24,rate);put(28,rate*2);put(32,1048578);put(40,a.size()*2);
   for(int i=0;i<a.size();i++){int16_t v=clamp(a[i],-.94f,.94f)*32767;memcpy(b+44+2*i,&v,2);}
   return data;
}
float blend(float x){return .59f*clamp((-x-23)/18,0.f,1.f)+.41f*clamp((-x-71)/57,0.f,1.f);}
vector<float> water(NSData* input){
   auto p=(const int16_t*)input.bytes;
   vector<float> b(input.length/2);
   for(size_t i=0;i<b.size();i++)b[i]=p[i]/32768.f;
   return b;
}
// The gallop continues out of view. Use the stride phase in hart::Rig,
// so pause, upgrades and repeated summons don't drift or double-trigger.
struct Footfall {
    int previous=-1;
    vector<float> clip;
    Footfall(){
        std::mt19937 rng(412);
        float l=0,h=0;
        for(int i=0;i<rate*.39;i++){
            float t=i/float(rate),n=rng()/2147483648.f-1.f;
            h+=.41f*(n-h);l+=.12f*(h-l);
            float sample=0;
            for(float beat:{0.f,.102f}){
                float z=t-beat;
                if(z<0)continue;
                float strike=.156f*sinf(502*z+4*(1-expf(-z*100)))*expf(-z*35)
                   +(.54f*l+.135f*(h-l))*expf(-z*53);
                sample+=strike*min(1.f,z*600)*(beat==0?1.f:.69f);
            }
            clip.push_back(sample);
        }
    }
    float gain(const Game& g){
        if(g.nova<=0 || g.stag.age<2.75f){previous=-1;return 0;}
        int stride=int((g.stag.age-2.75f)*1.696f);
        if(stride==previous)return 0;
        previous=stride;
        if(g.stag.burst_age<2.66f)return 0;
        return .238f*min(1.f,g.nova*1.6f)*min(1.f,g.stag.scale*1.3f)/(1.f+.033f*g.stag.reach);
    }
};
constexpr unsigned contact = 1u<<11;
struct Sound{
 AVAudioPlayer *lake,*music,*drain,*trot;
 Footfall hooves;
 void patrol(const Game& g){
    float volume=hooves.gain(g);
    if(volume<=0||muted)return;
    float x=g.stag.p.x-g.pos.x,y=g.stag.p.y-g.pos.y;
    trot.pan=clamp(.81f*(x*cosf(g.yaw)-y*sinf(g.yaw))/max(.1f,g.stag.reach),-.81f,.81f);
    trot.volume=volume;trot.currentTime=0;[trot play];
 }
 AVAudioPlayer* players[11][2];int cursor[11]{};
 bool muted=false;
 float prev=-1;
 void district(float x){
    float f=blend(x);
    if(fabs(f-prev)<.004)return;
    prev=f;
    lake.volume=.47f*f;players[10][0].volume=.58f*(1-.9*f);
 }
 void prepare(NSData* pcm, NSData* score, NSData* breath){
    trot=[[AVAudioPlayer alloc]initWithData:wav(hooves.clip) error:nil];[trot prepareToPlay];
    lake=[[AVAudioPlayer alloc]initWithData:wav(water(pcm)) error:nil];
    lake.numberOfLoops=-1;lake.volume=0.f;
    music=[[AVAudioPlayer alloc]initWithData:score error:nil];
    music.numberOfLoops=-1;music.volume=0;
    drain=[[AVAudioPlayer alloc]initWithData:wav(water(breath)) error:nil];
    drain.volume=.74;
    if(!music||music.duration<100||!drain||drain.duration<1.4)abort();
    [drain prepareToPlay];[music prepareToPlay];
    for(int i=0;i<=10;i++){
      auto d=wav(effect(i));
      for(int j=0;j<(i==10?1:2);j++){
        auto player=[[AVAudioPlayer alloc]initWithData:d error:nil];
        player.volume=i==10?.58:.75;
        if(i==10)player.numberOfLoops=-1;
        players[i][j]=player;
      }
    }
 }
 void sound(bool on,bool score,bool title){
   muted=!on;
   if(on&&score){
     if(!music.isPlaying){music.volume=0;[music play];}
     [music setVolume:title?.98f:.87f fadeDuration:.8];
   }else [music pause];
   if(on&&!title){
     if(!lake.isPlaying)[lake play];
     if(!players[10][0].isPlaying)[players[10][0] play];
   }else{
     [lake pause];[drain stop];[trot stop];prev=-1;
     for(auto& row:players)for(auto& p:row)[p stop];
   }
 }
 void trigger(int flags){
   if(muted)return;
   if(flags&contact && !drain.isPlaying){drain.currentTime=0;[drain play];}
   for(int i=0;i<10;i++)if(flags&(1<<i)){
      auto v=players[i][(cursor[i]++)%2];v.currentTime=0;[v play];
   }
 }
};
// Mix the same contact cue and environmental samples for captured play.
struct Replay{
 vector<float> mix,fx[12],air;
 Footfall hooves;
 int freeAt=0;
 Replay(int frames,NSData* waterData,NSData* breath):mix(frames*rate/30),air(water(waterData)){
   for(int i=0;i<11;i++)fx[i]=effect(i);
   fx[11]=water(breath);
 }
 void frame(const Game&g,int j){
    int start=j*rate/30;
    float hoof=hooves.gain(g);
    if(hoof>0)for(int k=0;k<hooves.clip.size() && start+k<mix.size();k++)
        mix[start+k]+=hoof*hooves.clip[k];
    float f=blend(g.flying?min(-88.f,g.pos.x):g.pos.x);
    for(int i=start;i<start+rate/30;i++)
       mix[i]+=.58f*(1-.9f*f)*fx[10][i%fx[10].size()]+.47f*f*air[i%air.size()];
    for(int k=0;k<12;k++)if(k!=10&&(g.sounds&(1<<k))){
       if(k==11){if(start<freeAt)continue;freeAt=start+fx[k].size();}
       for(int q=0;q<fx[k].size()&&start+q<mix.size();q++)
           mix[start+q]+=fx[k][q]*(k==11?.74f:.75f);
    }
 }
};
}
