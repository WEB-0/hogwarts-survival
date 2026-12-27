#pragma once
#include "world.h"
enum Surf {RAW,FLOOR,STONE,BRASS,BLACK,VELVET,GLOVE,PLUME,BONE,LUMEN,GLASS,EMBER,WOOD,SHADOW};
struct Vertex {F p,n,c;};
const P Z={0,0,1},X={1,0,0},Y={0,1,0};
const P gold={.72,.385,.102},brass={.421,.202,.049},iron={.079,.086,.107},silver={.54,.624,.71},ivory={.73,.71,.62},cyan={.15,2.38,4.12},aqua={.125,1.73,1.51},fire={3.72,1.01,.16};
struct Mesh{
 vector<Vertex> v;
 P o{},x=X,y=Y,z=Z;
 float flash=0;
 bool hand=false;
 void basis(P org=P{},P a=X,P b=Y,P c=Z){o=org;x=a;y=b;z=c;}
 P dir(P d){return x*d.x+y*d.y+z*d.z;}
 P pt(P d){return dir(d)+o;}
 void vertex(P a,P n,P col,int mat){
  v.push_back({make_float4(pt(a),float(mat)),make_float4(dir(n),hand?1.f:0.f),make_float4(col,flash)});
 }
 void tri(P a,P b,P c,P color,int mat){
   P n=cross(b-a,c-a);n*=1.f/(length(n)+1.e-10f);vertex(a,n,color,mat);vertex(b,n,color,mat);vertex(c,n,color,mat);
 }
 void quad(P a,P b,P c,P d,P color,int mat){
   tri(a,b,c,color,mat);tri(a,c,d,color,mat);
 }
 void box(P center,P u,P v0,P w,P color,int mat){
   for(int i=0;i<3;++i){
     for(float f:{-1.f,1.f})quad(center+w*f-u-v0,center+w*f+u-v0,center+w*f+u+v0,center+w*f-u+v0,color,mat);
     P s=u;u=v0;v0=w;w=s;
   }
 }
 void cone(P a,P b,float l,float r,P color,int mat,int k=9,bool close=true){
   if(length_squared(b-a)<.00000001f)return;
   P d=normalize(b-a),U=normalize(cross(d,fabs(d.z)<.95?Z:X)),V=cross(d,U);
   P u=U;
   for(int i=1;i<=k;i++){
      float t=i*tau/k;P w=U*cosf(t)+V*sinf(t);
      P p=a+l*u,q=a+l*w,h=b+r*w,j=b+r*u;
      quad(p,q,h,j,color,mat);
      if(close){if(l>0)tri(a,q,p,color,mat);if(r>0)tri(b,j,h,color,mat);}
      u=w;
   }
 }
 void ell(P p,P r,P color,int mat,int k=12,int row=8){
   auto emit=[&](float a,float b){P d=rot(a)*cosf(b)+Z*sinf(b);vertex(p+d*r,normalize(d/r),color,mat);};
   for(int i=0;i<row;i++){
     float e=i*kPi/row-kPi/2,h=e+kPi/row;
     for(int j=0;j<k;j++){
       float a=j*tau/k,b=a+tau/k;
       emit(a,e);emit(b,e);emit(b,h);emit(a,e);emit(b,h);emit(a,h);
     }
   }
 }
 void ribbon(P a,P b,P c,P d,P tint,int mat){
    quad(a,b,c,d,tint,mat);
 }
 void ring(P p,P u,P v0,float thick,P color,int mat,int k=64,float span=tau,float start=0){
    for(int i=0;i<k;i++){
       float t=start+i*span/k,q=t+span/k;
       P l=u*cosf(t)+v0*sinf(t),r=u*cosf(q)+v0*sinf(q);
       quad(p+l,p+r,p+r+normalize(r)*thick,p+l+normalize(l)*thick,color,mat);
    }
 }
};
struct Orb{F p,c;};
struct Art{
 Mesh stage,body,fx,held,spirit;vector<unsigned> antlerIndex;F rig[4]{}; void forge(); F shadows[16]; int shadowCount=0;
 vector<Orb> orbs;
 P eye,rt,vt,fw,tip;
 void glow(P p,float radius,P c,float fall=1.f){orbs.push_back({make_float4(p,radius),make_float4(c,fall)});}
 void arc(P a,P b,float w,P c){
   P u=cross(b-a,a-eye);float l=length(u);if(l<.000001f)return;
   u*=w/l;fx.quad(a-u,b-u,b+u,a+u,c,LUMEN);
 }
 size_t indoor=0,pitchStart=0,pitchEnd=0;void place(); vector<P> candles;vector<F> beacons;
 void wraith(P p,float t,float kind,float phase,float hit,float scale);
 void wand(const Game&g,float now,const State&s);
 void fill(const Game&g,float t,State&s);
};
