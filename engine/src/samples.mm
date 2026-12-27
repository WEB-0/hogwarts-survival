#include "renderer.h"
int main(){@autoreleasepool{
 Renderer r;r.init("data/");int w=1280,h=720;r.resize(w,h);
 vector<unsigned char> hud(w*h*4);
 Game g{};if(core_size()!=sizeof(g))abort();
 core_reset(&g,342,false);
 for(auto&e:g.enemy)e.hp=0;
 auto shot=[&](float x,float y,float z,float yaw,float pitch,float swing){
  g.pos=V{x,y};g.ground=z;g.layer=round(z/7.2);g.yaw=yaw;g.pitch=pitch;g.swing=swing;
  r.frame(g,1.54,nil,hud.data(),true);
 };
 g.level=8;shot(-72,5,0,0,.12,0);g.level=10;shot(-71,6.68,0,0,-.21,0);
 g.owns=1;g.flying=1;
 for(auto v:{V{-72,9},V{-71,8},V{-111,73},V{-72,72},V{-128,-35},V{-188,-26},V{-46,-35},V{10,-25}})
   fprintf(stderr,"Roof %.2f %.2f is %.2f\n",v.x,v.y,roof_height(v.x,v.y));
 shot(-72,7,23,0,-.349,0);shot(-72,72,41,2.52,-.24,0);
 shot(-195,27,54,2.08,-.24,0);shot(-218,-75,-13,1.43,.17,0);
 shot(233,-203,73,-.918,-.24,0);
 shot(86,-300,106,-.12,-.36,0);
 shot(-56,-117,115,.71,-.81,0);
}}
