#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <simd/simd.h>
using simd::float4; using simd::float3; using simd::normalize; using simd::cross; using simd::length; using simd::length_squared; using simd::make_float4; using simd::dot;
using F=float4;
using P=float3;
using std::vector;
using std::min;
using std::max;
using std::clamp;
constexpr float kPi=3.14159265359f, tau=kPi*2;
struct V{float x,y;};
struct Shade{V p,v;float z,hp,limit,phase,age,hit,floor;V waypoint;float next_z,steer;int kind;float ward_until,fear;V flee;};
struct Spark{V p,v;float z,vz,ttl,start;int kind;};
struct Gem{V p,v;int worth;float z,age;};
struct Ray{V from,to;float h1,h2,life,phase;};
enum{TITLE,LIVE,PICK,PAUSE,LOST};
struct Duel{
 int boss,phase,pattern,sequence;
 float spell_delay,windup; V danger; float danger_z,radius;
 V aim;float span,duration,impact;
};
struct Guardian{ V p;float z;V axis,dir;float age,scale,pitch;V charge;float side,reach,burst_age; };
struct Game{
 int mode,kills,level,wave,xp,need,pending,sounds,choices[3],skills[8];
 float time,yaw,pitch,hp,maxhp,imm,cast,cool,spawn,dash,dodge,shock,nova,walk,hurt,notice,heal;
 V pos,vel,dir,center;
 unsigned rng,spi,ri;float ground,swing,hold,pulse_z;int layer,stair,dest,zone;
 int encounters;float next_boss;Duel duel[2];
 float chill;int rank,flying,owns;float vz,takeoff,bank,blocked,unlock;
 float drain; V source; float perfect,saved; int dodged;
 Guardian stag;
 Shade vanishing[10];Shade enemy[84];Gem drops[256];Spark sparks[520];Ray rays[32];
};
extern "C" size_t core_size();
extern "C" float ward_duration(int rank);
extern "C" bool exposed(const Game*,size_t);
extern "C" void install_roofs(const float*,size_t,size_t);
extern "C" V rack_position(size_t);
extern "C" int broom_status(const Game*);
extern "C" float roof_height(float,float);
extern "C" float outside_height(float,float);
extern "C" float stair_surface(int,float);
extern "C" void core_reset(Game*,unsigned,bool);
extern "C" void step_game(Game*,float,float,float,int);
extern "C" void take_skill(Game*,size_t);
struct View {F eye,axis,r,u;};
struct State {F info,screen;View play;F fx,tip,shock,impact;};
inline View view(P eye,P target,float fov){
 auto fw=normalize(target-eye),side=normalize(cross(fw,P{0,0,1})),up=cross(side,fw);
 return {make_float4(eye,1.f/tanf(fov*kPi/360)),make_float4(fw,0),make_float4(side,0),make_float4(up,0)};
}
inline P point(V p,float z){return P{p.x,p.y,z};}
inline float len(V p){return hypotf(p.x,p.y);}
inline P rot(float a){return P{cosf(a),sinf(a),0};}
inline P up(float z){return P{0,0,z};}
inline P vec(float x,float y,float z){return P{x,y,z};}
inline float sq(float a){return a*a;}
inline float dice(float x){float q=sinf(x*31.26f+4.71f)*18796.f;return q-floorf(q);}
inline P lerp(P a,P b,float t){return a+t*(b-a);}
inline View eyeAt(P p,float yaw,float pitch,float fov){
 return view(p,p+P{sinf(yaw)*cosf(pitch),cosf(yaw)*cosf(pitch),sinf(pitch)},fov);
}
inline void camera(State &s,const Game&g,float t,float ratio){
 bool title=g.mode==TITLE;
 float yaw=title?1.713f+.031f*sinf(t*.23f):g.yaw;
 float pitch=title?.286f:g.pitch;
 float walk=min(1.f,len(g.vel)/5.f),bob=g.flying?.042f*sinf(t*2.4f):sinf(g.walk*2)*.028f*walk;
 if(!title)pitch+=g.hurt*.018f*sinf(t*71.f)+g.cast*.023f;
 if(!title && (g.stair>=0 || (g.zone==5 &&g.pos.y< -39 &&g.pos.y> -60))){
   float a=g.stair<0?kPi:kPi-(g.stair+g.swing*g.swing*(3-2*g.swing))*kPi*.5f;
   float factor=g.stair<0?min(-g.pos.y-39.f,60.f+g.pos.y):11.f-fabsf(g.pos.x*sinf(a)+(g.pos.y+64)*cosf(a));
   pitch+=.193f*clamp(factor/2.f,0.f,1.f)*cosf(yaw-a)*clamp(1.f-fabsf(pitch)*.99f,0.f,1.f);
 }
 float fov=(title?52.f:g.flying?62.f+walk*2.5f:55.f)+g.dodge*31.f;
 const P pos=title?vec(-160.21f,-32.16f,-16.29f):point(g.pos,g.ground+1.70f+bob);
 s.play=eyeAt(pos,yaw,pitch,fov);
 s.play.axis.w=ratio;
 if(g.flying){
   P across=s.play.r.xyz,vertical=s.play.u.xyz;float a=g.bank*.106;
   s.play.r.xyz=across*cosf(a)+vertical*sinf(a);s.play.u.xyz=vertical*cosf(a)-across*sinf(a);
 }
 float phase=title?.49f+.42f*sinf(t*.49f):g.swing;
 s.info=F{(title||g.flying)?-18.77f:g.pos.x< -64?-18.77f:g.layer*7.2f,t,phase*phase*(3-2*phase)*kPi*.5f,0};s.fx=F{g.hurt/.45f,g.dodge/.175f,g.heal/.75f,g.cast/.247f};
 P attacker=point(g.source,0)-point(g.pos,0);
 s.impact=F{g.drain/.82f,dot(attacker,s.play.r.xyz),dot(attacker,s.play.axis.xyz),g.perfect};
 s.shock=F{};
}

struct Mark { V p; int via; };
struct Guide { int count,goal; float metres; int wait; Mark path[64]; };
extern "C" void guide_route(const Game*, Guide*);
inline const Guide& directions(const Game&g){
   // Map and scene use exactly the same route for a given simulation frame.
   struct Key {V pos; float swing; int layer,stair,dest;};
   static thread_local Key last{};
   static thread_local Guide path{};
   static const Guide off{0,-1,0,-1,{}};
   if(g.level<10||g.flying||g.owns||g.mode==TITLE)return off;
   if(!path.count || g.pos.x!=last.pos.x || g.pos.y!=last.pos.y ||
       g.swing!=last.swing || g.layer!=last.layer || g.stair!=last.stair || g.dest!=last.dest){
        last={g.pos,g.swing,g.layer,g.stair,g.dest};
        guide_route(&g,&path);
   }
   return path;
}
