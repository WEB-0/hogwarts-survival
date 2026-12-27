#include "model.h"
#include "nimbus.h"
#include <cstdio>
#include "hart.h"
// Export the exact rest mesh and the game's weight functions. Bones are
// expressed relative to the barrel, as in the runtime forward kinematics.
static void writeStag(){
  const auto& m=hart::sculpt();
  const hart::Rig base({},X,1,.745f,1);
  FILE* f=fopen("bin/stag.vertices","wb");if(!f)abort();
  for(auto a:m.rest){
     P p=a.p;
     int l=2*(p.x>=0)+(p.y>=0);
     const auto [w,t,j,k]=base.legs[l].weights(p);
     float h=hart::Rig::neck(a),b=(a.kind==7?0:w)*(1-h);
     float r=(j==k?0:t)*b;
     F joints={0,1,float(2+4*l+j),float(2+4*l+k)}, weights={1-h-b,h,b-r,r};
     F v[]={make_float4(a.p,a.kind),make_float4(a.n,0),joints,weights};
     fwrite(v,sizeof(F),4,f);
  }
  fclose(f);
  f=fopen("bin/stag.triangles","wb");if(!f)abort();
  fwrite(m.index.data(),sizeof(unsigned),m.index.size(),f);fclose(f);
  f=fopen("bin/stag.motion","wb");if(!f)abort();
  for(int i=0;i<=24;i++){
     float time=i/24.f/1.696f;
     hart::Rig pose({},X,1.f,2.08f+time,1);
     auto sample=[&](P pivot,P q,float til,float pan=0.f){
        float values[]={time,pivot.x,pivot.z,-pivot.y,q.x,q.z,-q.y,til,pan};
        fwrite(values,sizeof(float),9,f);
     };
     P spine=up(1.066),head=vec(.44,0,1.18);
     sample({},pose.o+spine-hart::pitch(spine,pose.tilt),pose.tilt);
     sample(head,head,pose.nod,pose.look);
     for(auto& leg:pose.legs)for(auto& b:leg.b)sample(b.pivot,b.joint,atan2f(b.s,b.c));
  }
  fclose(f);
  fprintf(stderr,"Silver Stag: %zu vertices, %zu triangles, 18 bones\n",m.rest.size(),m.index.size()/3);
}

void writeMesh(const Mesh&mesh,const char*path){
  auto file=fopen(path,"wb");if(!file)abort();
  fwrite(mesh.v.data(),sizeof(Vertex),mesh.v.size(),file);fclose(file);
  fprintf(stderr,"%s %zu triangles\n",path,mesh.v.size()/3);
}
int main(){
  writeStag();
  Mesh n;nimbus::craft(n,false);writeMesh(n,"bin/nimbus.mesh");
  Art a{};a.eye=vec(0,-4,2);a.wraith(vec(0,0,2),1.54,0,1.23,0,1);a.forge();
  writeMesh(a.body,"bin/dementor.mesh");writeMesh(a.held,"bin/grip.mesh");
}
