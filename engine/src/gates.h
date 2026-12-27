#pragma once
// Check the actual triangles sent to Metal. Walking and spell visibility
// use a separate navigation graph, so neither catches scenery across a door.
inline void verifyWestDoors(Renderer &r) {
 auto check=[](P a,P b,P c,const char *mesh){
    if(min({a.x,b.x,c.x})>-18 || max({a.x,b.x,c.x})<-36 ||
       min({a.z,b.z,c.z})>3.4f || max({a.z,b.z,c.z})<.5f)return;
    // Project onto the YZ plane and intersect rays along the walking direction.
    P u=b-a,v=c-a;
    float det=u.y*v.z-u.z*v.y;
    if(fabsf(det)<1.e-7f)return;
    for(float door:{-35.f,-64.f}){
       if(min({a.y,b.y,c.y})>door+2 || max({a.y,b.y,c.y})<door-2)continue;
       for(int i=-4;i<=4;i++)for(float h:{.5f,1.7f,2.5f,3.4f}){
          float y=door+i*.5f-a.y,z=h-a.z;
          float s=(y*v.z-z*v.y)/det,t=(z*u.y-y*u.z)/det;
          if(s<0||t<0||s+t>1.f)continue;
          float x=a.x+u.x*s+v.x*t;
          // Eye level must see down the corridor. For the other heights,
          // check the opening and its approaches, up to the junction
          // before the aisle's raised wall sconces at x = -22.
          float end = h==1.7f ? -18.f : -23.f;
          if(x>=-36&&x<=end){
             fprintf(stderr,"West door obstruction in %s at %.3f %.3f %.3f\n",mesh,x,y+a.y,h);
             abort();
          }
       }
    }
 };
 auto stage=static_cast<const Vertex*>(r.terrain.contents);
 for(size_t i=0;i<r.art.indoor+r.outsideCount;i+=3)
   check(stage[i].p.xyz,stage[i+1].p.xyz,stage[i+2].p.xyz,"castle/terrain");
 auto p=static_cast<const F*>(r.spires.contents);
 auto idx=reinterpret_cast<const unsigned*>(p+r.nv)+r.nv;
 for(unsigned i=r.backdrop;i<r.ni;i+=3)
   check(p[idx[i]].xyz,p[idx[i+1]].xyz,p[idx[i+2]].xyz,"skyline");
 fprintf(stderr,"Both west doors clear at 72 sightlines (castle, terrain and skyline)\n");
}
