#pragma once
// The wand is the local Y axis. All sculpt dimensions are in millimetres.
namespace relic {
inline float merge(float a,float b,float k){
 float h=fmaxf(k-fabsf(a-b),0.f);return fminf(a,b)-.25f*h*h/k;
}
struct Phalanx{
 P base,axis;float r,dr,inv,blend;
 Phalanx(P a,P b,float ra,float rb,float k):base(a),axis(b-a),r(ra),dr(rb-ra),inv(1.f/length_squared(axis)),blend(k){}
 float field(P p)const{
   P v=p-base;float t=clamp(dot(v,axis)*inv,0.f,1.f);
   return length(v-axis*t)-(r+dr*t);
 }
};
struct Glove {
 vector<Phalanx> bones;
 Glove(){
   auto join=[&](P a,P b,float r,float h,float k){bones.emplace_back(a,b,r,h,k);};
   join(vec(70,-106,-22),vec(49,-48,-12),31,27,8);
   join(vec(43,-44,-12),vec(36,11,-19),23,19,12);
   join(vec(34,-37,-13),vec(20,-26,-25),20,15,9);
   join(vec(34,-31,-15),vec(29,26,-7),18,16,11);
   // Index to little finger. Stagger the knuckle line and compress the pads against wood.
   for(int j=0;j<4;j++){
     float y=33-21.7f*j+.53f*j*j,r=11.22f-j*.52f;
     P a=vec(35-j*2,y-5,-12-j*2),b=vec(14,y+1,-26+j*1.1f);
     P c=vec(-11,y+3,-22+j*.68f),d=vec(-23+j*.78f,y+4,-4);
     P e=vec(-19+j*.62,y+1.8,12-j*.85);
     join(a,b,14-j*.69,r+.66,5.9);
     join(b,c,r+.55,r,1.5);join(c,d,r,r-.95,1.35);join(d,e,r-.74,r-1.25,1.23);
   }
   join(vec(39,-49,0),vec(18,-32,12),22,16,9);
   join(vec(18,-32,12),vec(1,-16,23),16,13.8,4.6);
   join(vec(1,-16,23),vec(-18,3,25),13.7,12.8,2.9);
   join(vec(-18,3,25),vec(-26,27,14),12.8,11.35,2.2);
 }
 float field(P p)const{
    float d=1.e5f;
    for(auto&b:bones)d=merge(d,b.field(p),b.blend);
    // Creasing leather around flexing joints. Compression ridges share the same surface.
    float k=sinf(.92*p.z+.25*p.y+.14*p.x),u=p.y-.52*p.z+.012*p.x*p.x;
    d+=.38f*k*expf(-sq((p.z+8)*.086f))+.47f*sinf(u*.74f+.27*k)*expf(-sq((u+14)*.062f));
    return max(d,12.55f-sqrtf(p.x*p.x+p.z*p.z));
 }
 P normal(P p)const{
   constexpr float e=.61f;
   return normalize(vec(field(p+X*e)-field(p-X*e),field(p+Y*e)-field(p-Y*e),field(p+Z*e)-field(p-Z*e)));
 }
 void sculpt(Mesh&m){
   // Dual surface nets. A single manifold through the knuckles and the base of the thumb.
   const int width=91,height=108,depth=76,row=width,page=width*height,n=page*depth;
   P origin=vec(-53,-149,-76);float step=1.91;
   vector<float> grid(n);struct Node{P p,n,c;};vector<Node> nodes(n);
   for(int z=0,i=0;z<depth;z++)for(int y=0;y<height;y++)for(int x=0;x<width;x++,i++)
     grid[i]=field(origin+vec(x,y,z)*step);
   int off[]={0,1,row,1+row,page,page+1,page+row,page+row+1};
   auto delta=[](int i){return vec(i&1,(i>>1)&1,i>>2);};
   P leather=vec(.016,.017,.019);
   for(int z=1;z<depth-1;z++)for(int y=1;y<height-1;y++)for(int x=1;x<width-1;x++){
     int i=x+y*row+z*page,mask=0;
     for(int a=0;a<8;a++)if(grid[i+off[a]]<0)mask|=1<<a;
     if(mask==255||!mask)continue;
     P p{};int count=0;
     for(int a=0;a<7;a++)for(int d=1;d<8;d*=2)if(!(a&d)){
       int b=a|d;
       float l=grid[i+off[a]],r=grid[i+off[b]];
       if((l<0)==(r<0))continue;
       p+=lerp(delta(a),delta(b),l/(l-r));count++;
     }
     p=origin+(vec(x,y,z)+p/float(count))*step;
     P norm=normal(p);float occ=0;
     for(float h:{3.f,7.f,13.f,24.f})occ+=clamp(1-field(p+h*norm)/h,0.f,1.f);
     nodes[i]={p,norm,leather*(.21f+.79f*expf(-.91f*occ))};
     auto vert=[&](int j){auto&a=nodes[j];m.vertex(a.p,a.n,a.c,GLOVE);};
     auto face=[&](int a,int b,int c){
        if((mask&1)==((mask>>a)&1))return;
        if(!(mask&1))std::swap(b,c);
        vert(i);vert(i-b);vert(i-b-c);vert(i);vert(i-b-c);vert(i-c);
     };
     face(1,row,page);face(2,page,1);face(4,1,row);
   }
   // Reinforced finger panels with a fine contrasting seam around each knuckle.
   for(int j=0;j<4;j++){
     float y=33-21.7f*j+.53*j*j;
     for(int row=0;row<2;row++){
       P last;
       for(int k=0;k<=28;k++){
         float f=k/28.f;
         P p=vec(-30+8*f,j*-.25+y+3+(.5-f)*3,-11.5+row*3+f*3);
         float t=(f-.5f)*2.25f;
         p=vec(-23-12*cosf(t),y+3+9.1*sinf(t),-12+row*2.85+1.23*cosf(t));
         for(int z=0;z<5;z++)p-=normal(p)*field(p);
         if(k)m.cone(last,p,.58,.58,leather*(row==0?.32f:2.27f),GLOVE,6,false);
         last=p;
       }
     }
   }
   // Raised piping and individual saddler's stitches following the thumb seam.
   P prev;
   for(int i=0;i<100;i++){
      float f=i/99.f;P p;
      if(f<.58)p=lerp(vec(10,-47,19),vec(-25,2,32),f/.58f);
      else{float a=(f-.58f)/.42f;p=vec(-25-6*a,2+27*a,32-7*a*a);}
      for(int k=0;k<4;k++)p-=normal(p)*field(p);
      if(i){m.cone(prev,p,.83,.83,leather*1.84,GLOVE,6,false);
        P n=normal(p)*.64;
        if(i%5<=2)m.cone(prev+n,p+n,.49,.49,vec(.034,.037,.042),VELVET,5,false);}
      prev=p;
   }
 }
};
template<class Shape>void loft(Mesh&m,int rows,int count,P tint,int mat,Shape fn){
 struct Pair{P p,n;};vector<Pair> pts((rows+1)*count);
 auto at=[&](int i,int j)->Pair&{return pts[clamp(i,0,rows)*count+(j+count)%count];};
 for(int i=0;i<=rows;i++)for(int j=0;j<count;j++)at(i,j).p=fn(i/float(rows),tau*j/count);
 for(int i=0;i<=rows;i++)for(int j=0;j<count;j++){
   P n=cross(at(i+1,j).p-at(i-1,j).p,at(i,j+1).p-at(i,j-1).p);
   at(i,j).n=n/(1.e-9f+length(n));
 }
 auto emit=[&](int i,int j){auto a=at(i,j);m.vertex(a.p,a.n,tint,mat);};
 for(int i=0;i<rows;i++)for(int j=0;j<count;j++){
    emit(i,j);emit(i+1,j);emit(i+1,j+1);emit(i,j);emit(i+1,j+1);emit(i,j+1);
 }
}
void build(Mesh&m){
 m.hand=true;Glove().sculpt(m);
 // Double-sided bell sleeve. The cuff hangs below the wrist rather than
 // following its circumference. Velvet turns under a narrow folded edge.
 P wool=vec(.018,.019,.022),lining=vec(.151,.006,.009);
 P fore=normalize(vec(54,-93,-22)),wrist=vec(51,-59,-12);
 P a=normalize(cross(fore,Z)),b=cross(fore,a);
 auto sleeve=[&](float f,float q,float offset){
    float c=cosf(q),s=sinf(q);
    float lower=.5f+.5f*s;
    float hang=lower*lower;
    float pleats=5.1*sinf(q*5+.35f*sinf(8*f+q)+.9*f)+2.4*cosf(q*9-.64f+f*2.7f)
                +1.5f*sinf(q*13+1.66f*f)+.94f*cosf(q*19-f*2);
    float slack=expf(-f*6);
    float tuck=3.17f*sinf(f*31+2.8*sinf(2*q)+q)*expf(-sq((f-.19)*7));
    float h=2.8f+253*f+slack*(9.1*sinf(q*2-.29)+5.4*cosf(q*3)+14*s);
    float width=51+25*f+6*slack+pleats*(.87+.44*slack)+tuck+offset;
    P p=wrist+fore*h+(a*c+b*s)*(width+hang*(32+11*slack));
    return p-Z*(11+12*f+3.4*sinf(7*f));
 };
 loft(m,76,152,wool,VELVET,[&](float f,float q){return sleeve(f,q,0);});
 loft(m,27,152,lining,VELVET,[&](float f,float q){return sleeve(.38*f,q,-2.95);});
 loft(m,12,152,vec(.024,.023,.025),VELVET,[&](float f,float q){
    return sleeve(0,q,1.59f*cosf(f*kPi)-1.48f)-fore*(1.87f*sinf(f*kPi));
 });
 // Weight of the lining pulls it slightly forward on the underside.
 loft(m,10,152,vec(.127,.004,.005),VELVET,[&](float f,float q){
    return sleeve(0,q,-2.39f+1.32f*cosf(f*tau))-fore*(.74+1.59f*sinf(f*tau)+1.30f*sinf(q));
 });
 loft(m,8,152,wool*.67,VELVET,[&](float f,float q){
    return sleeve(.024f,q,.39f+.61f*cosf(f*tau))+fore*(.63f*sinf(f*tau));
 });
 // Plain knitted layer in the shadow between the leather wrist and the robe.
 loft(m,22,80,vec(.011,.012,.016),VELVET,[&](float f,float q){
    return wrist+fore*(87*f-13)+(a*cosf(q)+b*sinf(q))*(32+f*8+.58*cosf(q*42));
 });
 m.cone(wrist+fore*56,wrist+fore*63,40,49,wool*.4,VELVET,48);
 // A single piece of black walnut. The grip stays inside the closed hand.
 auto bell=[](float x){return expf(-x*x);};
 auto spine=[&](float y){
    float u=clamp((y-41)/379,0.f,1.f),f=sinf(kPi*u);
    return Y*y+f*(X*(3.45*sinf(u*8)-2.6)+Z*(4.39*sinf(8.7*u)+1.21*sinf(18*u)));
 };
 auto timber=[&](float y,float a){
    float u=clamp((y-65)/355,0.f,1.f);
    float r=13.3f-2.86f*(.5f+.5f*tanhf((y-97)/23))-7.62f*u
        +3.02f*bell((y-69)/21)+1.33f*bell((y-145)/21)+2.4f*bell((y+49)/8);
    float q=a+.009f*y+.23*sinf(.041*y);
    float flutes=.62*cosf(5*q)+.31*sinf(9*q+.017*y)+.23*cosf(2*q-.034*y)+.095*sinf(19*q+.1*y);
    r+=flutes*(.17f+1.56f*bell((y-86)/59)+.31f*(1-u));
    for(float knot:{74.f,112.f,151.f,244.f,335.f}){
      float t=a-knot*.093f;
      r+=bell((y-knot)/(knot>200?7:11))*powf(.5+.5*cosf(t),10)*(knot>200?.79f:2.14f);
    }
    if(y< -52)r*=sqrtf(max(.0001f,1-sq((y+52)/10)));
    if(y>416)r*=sqrtf(max(.0001f,1-sq((y-416)/4)));
    return spine(y)+(X*cosf(a)+Z*sinf(a))*r;
 };
 loft(m,289,56,vec(.255,.099,.032),WOOD,[&](float f,float q){return timber(-62+482*f,q);});
 // Irregular raised fibres following the figure of the wood at the root.
 for(int i=0;i<17;i++){
    float t=tau*dice(i+88),l=35+76*dice(i+12),o=48+67*dice(i+31);
    P prev{};
    for(int j=0;j<=25;j++){
       float u=j*.04,y=o+l*u,q=t-.008*y+.16*sinf(.086*y+i);
       P v=timber(y,q);
       float w=.035f+.28f*sinf(u*kPi);
       if(j)m.cone(prev,v,w,w,i%3?vec(.087,.024,.008):vec(.33,.141,.046),WOOD,5,false);
       prev=v;
    }
 }
}
}
