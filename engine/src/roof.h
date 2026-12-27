#pragma once
// Build a conservative aerial collision field once, including the roof slates,
// goalposts, flags, cliffs and tree canopies. The walkable interiors keep their own graph.
static void buildAirspace(const Art& art,const unsigned* raw){
 constexpr int W=1280,H=1152;
 vector<float> grid(W*H,-18.77f);
 auto stamp=[&](int x,int y,float z){
    if(unsigned(x)<W&&unsigned(y)<H)grid[y*W+x]=max(grid[y*W+x],min(147.f,z));
 };
 auto draw=[&](P a,P b,P c){
    P scale={2,2,1},base={680,660,0};
    a=a*scale+base;b=b*scale+base;c=c*scale+base;
    int l=max(0,int(floorf(min({a.x,b.x,c.x})))),r=min(W-1,int(max({a.x,b.x,c.x})));
    int top=max(0,int(floorf(min({a.y,b.y,c.y})))),end=min(H-1,int(max({a.y,b.y,c.y})));
    if(l>r||top>end)return;
    for(auto p:{a,b,c})stamp(int(p.x),int(p.y),p.z);
    P u=b-a,v=c-a;
    float den=u.x*v.y-u.y*v.x;
    if(fabs(den)<.00002f)return;
    for(int y=top;y<=end;y++)for(int x=l;x<=r;x++){
       float s=x+.5f-a.x,t=y+.5f-a.y;
       float h=(s*v.y-t*v.x)/den,k=(u.x*t-u.y*s)/den;
       if(h>=0&&k>=0&&h+k<=1)stamp(x,y,a.z+u.z*h+v.z*k);
    }
 };
 auto points=reinterpret_cast<const F*>(raw+4);
 auto index=raw+4+5*raw[0];
 for(unsigned i=raw[2];i<raw[1];i+=3)
    draw(points[index[i]].xyz,points[index[i+1]].xyz,points[index[i+2]].xyz);
 const auto& v=art.stage.v;
 for(size_t i=art.indoor;i<v.size();i+=3){
    int mat=int(v[i].p.w);
    if(mat==54||mat==55||mat==71)continue;
    draw(v[i].p.xyz,v[i+1].p.xyz,v[i+2].p.xyz);
 }
 vector<float> expanded=grid;
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
    float z=grid[W*y+x];
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)z=max(z,grid[(y+j)*W+x+i]);
    expanded[W*y+x]=z;
 }
 install_roofs(expanded.data(),W,H);
}
