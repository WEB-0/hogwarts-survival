#include "model.h"
#include "nimbus.h"
#include "hart.h"
#include <map>
#include <array>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <fstream>
#include "tones.h"
static void saveRoof(const float* p,size_t w,size_t h){
 FILE* f=fopen("build/roof.bin","wb"); fwrite(p,4,w*h,f);fclose(f);
}
#define install_roofs saveRoof
#include "roof.h"
struct Key{uint16_t p[3];uint8_t mat,tag;int8_t n[3];uint8_t wind,c[3],spare;
 bool operator==(const Key& o)const{return !memcmp(this,&o,16);}
};
struct Hash{size_t operator()(const Key& k)const{uint64_t p[2];memcpy(p,&k,16);return p[0]*0x9e3779b97f4a7c15ULL+p[1]*0xc6a4a7935bd1e995ULL;}};
static_assert(sizeof(Key)==16);
FILE* out;uint32_t groups;
void num(uint32_t n){fwrite(&n,4,1,out);}
template<class T>void buf(const vector<T>& v){fwrite(v.data(),sizeof(T),v.size(),out);}
void begin(const char* path){out=fopen(path,"wb");groups=0;num(0);}
void end(){rewind(out);num(groups);fclose(out);}
void batch(int zone,const vector<Vertex>& v){
 if(v.empty())return;
 P low=v[0].p.xyz,high=low;
 for(auto& a:v){low=simd::min(low,a.p.xyz);high=simd::max(high,a.p.xyz);}
 auto span=simd::max(high-low,vec(.001,.001,.001));
 vector<Key> verts;vector<uint32_t> ix;
 std::unordered_map<Key,uint32_t,Hash> unique;
 for(auto& a:v){
   Key k={};k.mat=roundf(a.p.w);k.tag=zone>=2&&zone<=5?6:max(0.f,-a.n.w);
   k.wind=clamp(a.c.w*255.f,0.f,255.f);
   for(int i=0;i<3;i++){
    k.p[i]=roundf((a.p[i]-low[i])/span[i]*65535.f);
    k.n[i]=roundf(clamp(a.n[i]*127.f,-127.f,127.f));
    k.c[i]=roundf(clamp(sqrtf(max(0.f,a.c[i]))*112.f,0.f,255.f));
   }
   auto [it,fresh]=unique.emplace(k,verts.size());
   if(fresh)verts.push_back(k);ix.push_back(it->second);
 }
 groups++;num(zone);num(verts.size());num(ix.size());fwrite(&low,4,3,out);fwrite(&span,4,3,out);
 buf(verts);
 if(verts.size()<65536){
    vector<uint16_t> idx(ix.begin(),ix.end());buf(idx);if(ix.size()%2){uint16_t zero=0;fwrite(&zero,2,1,out);}
 }else buf(ix);
}
using Bins=std::map<std::array<int,4>,vector<Vertex>>;
void put(Bins& bins,int zone,const Vertex* t,float unit){
 P c=(t[0].p.xyz+t[1].p.xyz+t[2].p.xyz)/3.f;
 bool stair=t[0].n.w<0&&zone==1;
 if(stair){zone=6;c=vec(0,-64,0);}
 auto& v=bins[{zone,int(floor(c.x/unit)),int(floor(c.y/unit)),int(floor(c.z/(unit*1.5)))}];
 v.insert(v.end(),t,t+3);
}
void emit(Bins& bins,const char* name){
 begin(name);
 for(auto& [k,v]:bins)batch(k[0],v);
 fprintf(stderr,"%s %u chunks %.2fMB\n",name,groups,ftell(out)/1.e6);bins.clear();end();
}
void stag(){
 auto& m=hart::sculpt();
 hart::Rig base({},X,1,.745f,1);
 out=fopen("build/hart.bin","wb");num(m.rest.size());num(m.index.size());
 for(auto a:m.rest){
   P p=a.p;int l=2*(p.x>=0)+(p.y>=0);
   auto [w,t,j,k]=base.legs[l].weights(p);
   float h=hart::Rig::neck(a),b=(a.kind==7||p.z>=1.19?0:w)*(1-h),r=(j==k?0:t)*b;
   F v[]={make_float4(a.p,a.kind),make_float4(a.n,0),{0,1,float(2+4*l+j),float(2+4*l+k)},{1-h-b,h,b-r,r}};
   fwrite(v,16,4,out);
 }
 buf(m.index);
 for(int hand:{-1,1})for(int frame=0;frame<=128;frame++){
    float age=frame<=96?2.08f*frame/96:2.08f+(frame-96)/32.f/1.696f;
    hart::Rig r({},X,1,age,hand);
    for(int j=0;j<18;j++){
     auto deform=[&](P p){
       if(j==1){P h=vec(.44,0,1.18);p=h+r.bend(p-h);}
       if(j>=2)p=r.legs[(j-2)/4].b[(j-2)%4].apply(p);
       return r.o+up(1.066)+hart::pitch(p-up(1.066),r.tilt);
     };
     P o=deform({});F b[]={make_float4(deform(X)-o,0),make_float4(deform(Y)-o,0),make_float4(deform(Z)-o,0),make_float4(o,1)};
     fwrite(b,16,4,out);
    }
 }
 fclose(out);
}
int main(){
 std::ifstream f("data/spires",std::ios::binary|std::ios::ate);vector<unsigned> raw(f.tellg()/4);f.seekg(0);f.read((char*)raw.data(),raw.size()*4);
 Art a;a.forge();a.place();buildAirspace(a,raw.data());
 fprintf(stderr,"triangles interior %zu exterior %zu held %zu\n",a.indoor/3,(a.stage.v.size()-a.indoor)/3,a.held.v.size()/3);
 Bins bins;
 for(size_t i=0;i<a.stage.v.size();i+=3){
   int zone=i<a.indoor?1:(i>=a.pitchStart&&i<a.pitchEnd?3:2);
   auto v=a.stage.v.data()+i;
   if(v->p.w!=55)put(bins,zone,v,zone==1?12:24);
 }
 vector<Vertex>().swap(a.stage.v);
 emit(bins,"build/grounds.bin");
 auto p=(F*)(raw.data()+4);auto n=raw.data()+4+4*raw[0];auto indices=n+raw[0];
 for(unsigned i=0;i<raw[1];i+=3){
   Vertex t[3];
   for(int k=0;k<3;k++){
    auto j=indices[i+k],bits=n[j];F q=p[j];q.w+=80;
    t[k]={q,{(bits&1023)/511.f-1,((bits>>10)&1023)/511.f-1,((bits>>20)&1023)/511.f-1,-6},{.72,.7,.64,0}};
   }
   put(bins,i<raw[2]?4:5,t,i<raw[2]?355:28);
 }
 emit(bins,"build/castle.bin");
 begin("build/actors.bin");batch(10,a.held.v);
 for(int i=0;i<3;i++){
  Art w;w.eye=vec(0,-(4+i*3.3),0);w.wraith({},1.54,0,1.23,0.,1.);
  fprintf(stderr,"wraith %d: %zu\n",i,w.body.v.size()/3);batch(11+i,w.body.v);
 }
 Mesh broom;nimbus::craft(broom,true);batch(14,broom.v);
 for(int k=0;k<2;k++)for(int open=0;open<2;open++){
   Art b;Game g{};g.mode=LIVE;g.level=open?10:2;g.pos=rack_position(k);g.owns=!open;
   nimbus::scene(b,g,0);batch(15+open,b.body.v);
 }
 end();stag();
 out=fopen("build/lamps.bin","wb");num(a.beacons.size());num(a.candles.size());
 buf(a.beacons);for(auto p:a.candles)fwrite(&p,4,3,out);
 for(int z=0;z<14;z++)for(int y=0;y<60;y++)for(int x=0;x<52;x++){
    P q=vec(4*x-170,4*y-98,4*z-18);
    auto lamps=a.beacons;
    std::partial_sort(lamps.begin(),lamps.begin()+6,lamps.end(),[&](F l,F b){return length_squared(l.xyz-q)<length_squared(b.xyz-q);});
    fwrite(lamps.data(),16,6,out);
 }
 fclose(out);
 out=fopen("build/cues.bin","wb");
 for(int i=0;i<=11;i++){auto clip=i==11?echo::Footfall().clip:echo::effect(i);num(clip.size());for(float a:clip){int16_t s=clamp(a,-.94f,.94f)*32767;fwrite(&s,2,1,out);}}
 fclose(out);
}
