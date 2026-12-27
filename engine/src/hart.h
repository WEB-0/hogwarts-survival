#pragma once
#include <array>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
// Right-handed local frame: +X nose, +Y left, +Z up. Lengths in metres.
namespace hart {
static float ease(float x){x=clamp(x,0.f,1.f);return x*x*(3-2*x);}
static P pitch(P p,float a){return vec(cosf(a)*p.x-sinf(a)*p.z,p.y,p.x*sinf(a)+p.z*cosf(a));}
static P yaw(P p,float a){return vec(cosf(a)*p.x-sinf(a)*p.y,p.y*cosf(a)+p.x*sinf(a),p.z);}
static P unit(P p){return p/max(.000001f,length(p));}
struct SkinPoint{P p,n;float kind;};
struct Sculpture{
 vector<SkinPoint> rest;
 vector<unsigned> index;
 void face(unsigned a,unsigned b,unsigned c){index.insert(index.end(),{a,b,c});}
 void quad(int a,int b,int c,int d){face(a,b,c);face(a,c,d);}
 unsigned add(P p,P n,int k=0){rest.push_back({p,n,float(k)});return rest.size()-1;}
 // The muscle volumes join on an implicit surface. Surface nets keep the
 // neck, withers, belly and upper legs continuous when the skeleton bends.
 void skin(){
   constexpr int A=171,B=61,C=152,AB=A*B;
   const float h=.013f;
   P org=vec(-.88,-.39,-.09);
   vector<float> field(AB*C,.7f);
   auto muscle=[&](P center,P radius,float angle=0.f,float blend=.054f,bool carve=false){
       float c=cosf(angle),s=sinf(angle);
       P extent=vec(fabsf(c)*radius.x+fabsf(s)*radius.z,radius.y,fabsf(c)*radius.z+fabsf(s)*radius.x);
       extent+=.11f;
       P lo=simd::max((center-org-extent)/h,P{1,1,1});
       P hi=simd::min((center-org+extent)/h,P{A-2,B-2,C-2});
       float k=simd::reduce_min(radius);
       for(int z=lo.z;z<=hi.z;z++)for(int y=lo.y;y<=hi.y;y++)for(int x=lo.x;x<=hi.x;x++){
           P r=org+h*vec(x,y,z)-center;
           float d=(length(vec(c*r.x+s*r.z,r.y,c*r.z-s*r.x)/radius)-1.f)*k;
           float &cell=field[x+y*A+z*AB];
           float old=carve?-cell:cell;
           float join=max(0.f,blend-fabsf(d-old));
           float val=min(old,d)-join*join*(.25f/blend);
           cell=carve?-val:val;
       }
   };
   // Barrel, brisket, abdominal tuck, lumbar bridge and rump.
   muscle(vec(.075,0,1.046),vec(.558,.239,.292),-.055);
   muscle(vec(.35,0,1.065),vec(.268,.23,.328),.18,.094);
   muscle(vec(-.294,0,1.101),vec(.415,.201,.209),-.07,.074);
   muscle(vec(-.46,0,1.114),vec(.237,.227,.228),.14,.071);
   muscle(vec(-.648,0,1.142),vec(.143,.061,.068),.96,.029);
   // Nape, dewlap and the long throat of a mature stag.
   muscle(vec(.544,0,1.303),vec(.403,.19,.232),.969,.085);
   muscle(vec(.662,0,1.486),vec(.335,.142,.156),1.001,.068);
   muscle(vec(.62,0,1.261),vec(.28,.134,.145),1.177,.045);
   muscle(vec(.775,0,1.682),vec(.218,.124,.13),.87,.044);
   muscle(vec(.844,0,1.746),vec(.178,.128,.142),-.37,.044);
   muscle(vec(.943,0,1.689),vec(.206,.102,.101),-.493,.044);
   muscle(vec(1.067,0,1.635),vec(.141,.076,.071),-.517,.032);
   muscle(vec(1.004,0,1.589),vec(.178,.071,.052),-.385,.022);
   muscle(vec(1.16,0,1.576),vec(.063,.073,.061),-.24,.016);
   for(float side:{-1.f,1.f}){
     auto at=[&](float x,float y,float z){return vec(x,side*y,z);};
     // Cheek, brow ridge and recessed socket.
     muscle(at(.879,.067,1.668),vec(.103,.061,.086),-.44,.029);
     muscle(at(.929,.092,1.779),vec(.077,.037,.036),-.21,.014);
     muscle(at(.749,.074,1.837),vec(.068,.049,.087),.49,.024);
     muscle(at(.935,.13,1.737),vec(.052,.037,.039),-.09,.017,true);
     // Scapula, deltoid, triceps, radius, carpus, cannon bone and pastern.
     muscle(at(.364,.148,1.15),vec(.221,.114,.116),-.953,.035);
     muscle(at(.29,.20,1.135),vec(.161,.066,.046),-1.156,.026);
     muscle(at(.476,.198,1.048),vec(.18,.051,.064),-1.36,.025);
     muscle(at(.433,.143,1.023),vec(.161,.115,.204),-.16,.046);
     muscle(at(.348,.151,.89),vec(.193,.093,.116),.89,.032);
     muscle(at(.336,.15,.737),vec(.154,.064,.069),-1.26,.031);
     muscle(at(.39,.15,.62),vec(.178,.04,.044),-1.32,.024);
     muscle(at(.422,.151,.487),vec(.048,.044,.064),.02,.012);
     muscle(at(.43,.152,.325),vec(.169,.029,.032),-1.51,.015);
     muscle(at(.437,.152,.154),vec(.038,.036,.048),0,.016);
     muscle(at(.463,.153,.105),vec(.078,.031,.031),-1.01,.012);
     // Pelvis, quadriceps, hamstrings, shin, raised hock, metatarsus.
     muscle(at(-.439,.132,1.051),vec(.231,.144,.264),.31,.049);
     muscle(at(-.365,.147,.932),vec(.166,.117,.203),.613,.037);
     muscle(at(-.398,.237,1.019),vec(.188,.056,.105),-1.18,.037);
     muscle(at(-.545,.137,.926),vec(.255,.101,.116),1.165,.049);
     muscle(at(-.418,.15,.734),vec(.205,.085,.091),.781,.039);
     muscle(at(-.527,.151,.612),vec(.168,.046,.055),.985,.019);
     muscle(at(-.591,.151,.537),vec(.057,.044,.073),-.26,.023);
     muscle(at(-.57,.15,.342),vec(.184,.032,.036),-1.471,.023);
     muscle(at(-.55,.152,.158),vec(.041,.037,.054),0,.017);
     muscle(at(-.522,.152,.104),vec(.08,.033,.035),-1.018,.01);
   }
   auto grad=[&](int i){return vec(field[i+1]-field[i-1],field[i+A]-field[i-A],field[i+AB]-field[i-AB]);};
   vector<int> cell(field.size(),-1);
   int delta[]={1,A,AB};
   for(int z=1;z<C-2;z++)for(int y=1;y<B-2;y++)for(int x=1;x<A-2;x++){
      int id=x+y*A+z*AB;
      if(fabsf(field[id])>.056f)continue;
      P sum{},normal{};int count=0;
      for(int d=0;d<3;d++)for(int u=0;u<=1;u++)for(int v=0;v<=1;v++){
          int j=(d+1)%3,k=(d+2)%3,i=id+u*delta[j]+v*delta[k],b=i+delta[d];
          float f=field[i],g=field[b];if((f<0)==(g<0))continue;
          float t=f/(f-g);
          P a{};a[d]=t;a[j]=u;a[k]=v;
          sum+=a;normal+=lerp(grad(i),grad(b),t);count++;
      }
      if(!count)continue;
      int n=cell[id]=add(org+(vec(x,y,z)+sum/float(count))*h,unit(normal));
      for(int d=0;d<3;d++)if((field[id]<0)!=(field[id+delta[d]]<0)){
         int j=delta[(d+1)%3],k=delta[(d+2)%3];
         int b=cell[id-j],c=cell[id-j-k],e=cell[id-k];
         if(b>=0&&c>=0&&e>=0)quad(n,b,c,e);
      }
   }
 }

 void strand(std::initializer_list<F> points,int kind,int sides=11,int parts=5){
    vector<F> p(points);
    auto at=[&](int i){return p[clamp(i,0,int(p.size()-1))];};
    int base=rest.size();
    P u=Y;
    for(int k=0;k<=(int(p.size())-1)*parts;k++){
       int i=min(k/parts,int(p.size())-2);
       float t=k/float(parts)-i;
       F a=at(i),b=at(i+1),m=.5f*(b-at(i-1)),q=.5f*(at(i+2)-a);
       F h=(3.f*(b-a)-2.f*m-q),j=(2.f*(a-b)+m+q);
       F pos=a+t*(m+t*(h+t*j)),dv=m+t*(2.f*h+3.f*t*j);
       P w=unit(dv.xyz);
       if(fabsf(dot(u,w))>.98)u=X;
       P v=unit(cross(w,u));u=unit(cross(v,w));
       for(int l=0;l<sides;l++){
          float theta=tau*l/sides;
          P n=u*cosf(theta)+v*sinf(theta);
          float radius=max(.00032f,pos.w)*(1.f+.051f*cosf(5*theta+k*.2f));
          add(pos.xyz+n*radius,unit(n-w*dv.w/max(.0001f,length(dv.xyz))),kind);
          int f=base+k*sides+l,g=base+k*sides+(l+1)%sides;
          if(k)quad(f-sides,g-sides,g,f);
       }
    }
 }
 void oval(P p,P r,int kind,float tilt=0,float turn=0){
    int k=rest.size(),n=16;
    for(int i=0;i<=9;i++)for(int j=0;j<n;j++){
        float t=kPi*(i/9.f-.5f);
        P a=rot(j*tau/n)*cosf(t)+Z*sinf(t);
        add(p+yaw(pitch(a*r,tilt),turn),yaw(pitch(unit(a/r),tilt),turn),kind);
        int b=k+n*i+j,c=k+n*i+(j+1)%n;
        if(i)quad(b-n,b,c,c-n);
    }
 }
 void details(float d){
    auto at=[&](float x,float y,float z){return vec(x,y*d,z);};
    auto knot=[&](float x,float y,float z,float r){return make_float4(at(x,y,z),r);};
    // Pedicle and coronet, brow, bez, trez, royal tines and a forked crown.
    float v=d>0?.028f:0;
    auto b=knot(.767,.092,1.847,.042),c=knot(.674,.198,2.045,.032);
    auto f=knot(.459-v,.347,2.234,.027),k=knot(.267-v,.435,2.454,.019);
    strand({b,knot(.745,.12,1.933,.037),c,knot(.551,.311,2.148,.029),f,
          knot(.371-v,.39,2.378,.022),k,knot(.172-v,.435,2.569+v,.012),knot(.136,.391,2.72+v,.0006)},1,15,6);
    strand({knot(.747,.132,1.943,.026),knot(.837,.177,1.951,.021),knot(.99,.168,2.016,.013),knot(1.098,.132,2.147-v,.0006)},1);
    strand({c,knot(.754,.259,2.082,.018),knot(.857,.289,2.165,.011),knot(.926+v,.279,2.291,.0006)},1);
    strand({f,knot(.525,.403,2.309,.019),knot(.652,.426,2.432-v,.011),knot(.695,.398,2.566-v,.0006)},1);
    strand({knot(.354-v,.397,2.393,.021),knot(.382,.443,2.502,.016),knot(.446,.45,2.645,.008),knot(.461,.414,2.737+v,.0006)},1);
    strand({k,knot(.13-v,.492,2.495,.015),knot(.054-v,.512,2.57,.011),knot(-.027-v,.495,2.671-v,.0006)},1);
    strand({k,knot(.25,.391,2.539,.014),knot(.289,.307,2.673-v,.0006)},1);
    if(d<0)strand({knot(.12,.488,2.502,.013),knot(.098,.56,2.545,.009),knot(.09,.612,2.647,.0006)},1);
    for(int i=0;i<16;i++){
        P q=at(.753,.112,1.908)+rot(tau*i/16)*.039f;
        oval(q,vec(.008,.008,.012+dice(i)*.011),1);
    }
    // Ears are cupped leaves with a rolled rim and a shaded inner surface.
    P base=at(.758,.087,1.761),tip=at(.601,.349,1.891);
    P dir=unit(tip-base),across=unit(cross(dir,X))*d,front=unit(cross(across,dir))*d;
    int start=rest.size();
    for(int i=0;i<=20;i++)for(int j=0;j<=10;j++){
       float t=i/20.f,u=j*.2f-1,sz=.009f+.063f*powf(max(0.f,sinf(kPi*t)),.71);
       P n=unit(front-across*1.15*u);
       add(lerp(base,tip,t)+sz*(u*across+front*(.56*u*u-.22)),n,abs(j-5)>=4?0:2);
       int m=start+i*11+j;if(i&&j)quad(m-12,m-1,m,m-11);
    }
    P eye=at(.934,.119,1.736);
    oval(eye,vec(.036,.02,.024),3,-.13,.21*d);
    oval(eye+at(.007,.017,.003),vec(.019,.006,.011),4,-.08,.19*d);
    oval(eye+at(.012,.024,.008),vec(.004,.0015,.004),5);
    strand({knot(.896,.116,1.745,.005),knot(.934,.136,1.759,.007),knot(.973,.112,1.739,.002)},2,7);
    oval(at(1.181,.053,1.589),vec(.021,.014,.011),3,.27,-d*.54);
    strand({knot(1.204,.033,1.546,.003),knot(1.138,.069,1.542,.004),knot(1.072,.075,1.563,.002),knot(1.019,.069,1.592,.001)},3,6);
    // Split hooves with narrow hair lines and dewclaws.
    for(float x:{.49f,-.496f})for(float w:{-1.f,1.f}){
       oval(at(x,.151+w*.023,.052),vec(.078,.023,.042),6,-.45);
       oval(at(x-.073,.151+w*.023,.118),vec(.016,.011,.024),6,.37);
    }
    // A fringe of guard hairs breaks the underside of the neck and tail.
    for(int i=0;i<345;i++){
       float seed=i+908+7*d,h=dice(seed),u=dice(seed+179);
       P p=at(.636+.227*h,.105*u,1.127+.439*h);
       float len=.048+.098*dice(seed+314);
       P tip=p+at(-len*.14,.016+u*.021,-len);
       P side=vec(.008,d*.004,.002);
       int a=add(p-side,unit(at(.7,.61,-.3)),7);
       add(p+side,unit(at(.47,.78,-.12)),7);add(tip,unit(at(.7,.61,-.3)),7);face(a,a+1,a+2);
    }
 }
 Sculpture(){
    skin();
    oval(vec(1.181,0,1.583),vec(.047,.069,.043),2,-.43);
    details(-1);details(1);
 }
};
inline const Sculpture& sculpt(){static const Sculpture model;return model;}

// Global rotations per segment. The hoof always follows its own pastern,
// which in turn follows the carpus (front) or the hock (rear).
struct Bone{
 P pivot,joint;
 float c,s;
 P turn(P p)const{return vec(c*p.x-s*p.z,p.y,s*p.x+c*p.z);}
 P apply(P p)const{return joint+turn(p-pivot);}
};
struct Leg{
 Bone b[4];
 void build(bool fore,float phase){
    static const F front[]={
       {.32,.83,-.98,-1.25}, {.44,.81,.19,-.52}, {.29,.52,.64,.46},
       {.08,.02,.12,.04}, {-.24,-.54,-.59,-.76}, {-.55,-.15,-1.31,-1.47}
    };
    static const F rear[]={
       {-.86,-.58,-.92,-1.1}, {-.51,-.39,-.59,-.96},{.13,.11,.22,-.56},
       {.67,.53,.86,.24}, {.32,.23,.47,.46}, {-.36,-.32,-.26,-.52}
    };
    phase=(phase-floorf(phase))*6;
    int k=int(phase)%6;float t=phase-floorf(phase);
    auto f=fore?front:rear;
    F a=f[k],d=f[(k+1)%6],m=(d-f[(k+5)%6])*.5f,n=(f[(k+2)%6]-a)*.5f;
    F angle=a+t*(m+t*(3*(d-a)-2*m-n+t*(2*(a-d)+m+n)));
    P shoulder[]={vec(.431,0,1.15),vec(.332,0,.784),vec(.422,0,.487),vec(.437,0,.154)};
    P haunch[]={vec(-.43,0,1.15),vec(-.319,0,.83),vec(-.591,0,.537),vec(-.55,0,.158)};
    auto q=fore?shoulder:haunch;
    for(int i=0;i<4;i++)b[i]={q[i],i?b[i-1].apply(q[i]):q[i],cosf(angle[i]),sinf(angle[i])};
 }
 struct Influence{float w,t;int j,a;};
 Influence weights(P p)const{
    float z=p.z;
    float w=ease((1.19f-z)/.46f);
    float flank=ease((fabsf(p.x)-.11f)/.16f)*ease((fabsf(p.y)-.014f)/.11f);
    w*=1.f-ease((z-.628f)/.097f)*(1.f-flank);
    int a=z>b[1].pivot.z+.115f?0:z>b[2].pivot.z+.063f?1:z>b[3].pivot.z+.04f?2:3;
    int j=max(0,a-1);
    float r=a==1?.115f:a==2?.063f:.04f;
    float t=ease(.5f+(b[a].pivot.z-z)*(.5f/r));
    return {w,t,j,a};
 }
 void move(P p,P n,P& u,P& v)const{
    const auto [w,t,j,a]=weights(p);
    u=lerp(p,lerp(b[j].apply(p),b[a].apply(p),t),w);
    v=lerp(n,lerp(b[j].turn(n),b[a].turn(n),t),w);
 }
};
struct Rig{
 Leg legs[4];
 P o,forward,left;
 float scale,tilt,nod,look;
 Rig(P ground,P dir,float size,float age,float side):o(ground),forward(dir),left(cross(Z,dir)),scale(size){
    // Extended first leap, then the shorter beats of a running gallop.
    float cycle=(age-.622f)*.926f+.77f*max(0.f,age-1.05f);
    float t=tau*cycle;
    for(int i=0;i<4;i++)legs[i].build(i>=2,cycle+(i%2?.065f:-.065f));
    tilt=.101f*cosf(t+.53f)+.18f*(1-ease(age/.63f));
    nod=-tilt*.66f+.08f*sinf(t-.14f)-.125f*ease((age-.87f)/.56f);
    look=side*(.255f-.50f*ease((age-.83f)/.58f)+.28f*ease((age-1.52f)/.55f));
    o+=Z*size*(.207f+.112f*cosf(t)+.186f*(1-ease((age-.63f)/.5f)));
 }
 P orient(P v)const{return forward*v.x+left*v.y+Z*v.z;}
 P bend(P v)const{return yaw(pitch(v,nod),look);}
 static float neck(SkinPoint a){
    P p=a.p;
    if(a.kind==1||p.z>1.579f)return 1;
    return ease((p.z-1.15f)/.378f)*ease((p.x-.05f)/.42f);
 }
 Vertex skin(SkinPoint a)const{
    P p=a.p,n=a.n,u=p,v=n;
    if(p.z<1.19f && a.kind!=7)legs[(p.x>=0?2:0)+(p.y>=0?1:0)].move(p,n,u,v);
    if(a.kind==1||(p.z>1.15f&&p.x>.05f)){
       P joint=vec(.44,0,1.18);
       float w=neck(a);
       u=lerp(u,joint+bend(p-joint),w);v=lerp(v,bend(n),w);
    }
    P q=up(1.066f);
    P pos=o+orient(q+pitch(u-q,tilt))*scale;
    return {make_float4(pos,16.f),make_float4(orient(pitch(v,tilt)),0.f),make_float4(p,a.kind)};
 }
 P at(P p)const{return skin({p,Z,0}).p.xyz;}
 void pose(Mesh& m)const{
    const auto& a=sculpt();
    m.v.resize(a.rest.size());
    for(size_t i=0;i<a.rest.size();i++)m.v[i]=skin(a.rest[i]);
 }
};

// Fade across a camera-facing strip in the fragment shader. Continuous
// tangents at the samples keep the taper of the wisps free of cracks.
template<class Curve> static void veil(Art& a,Curve sample,float width,P color,float seed){
   P l{},r{};
   auto put=[&](P p,float x,float t){a.fx.v.push_back({make_float4(p,19),F{x,t,seed,0},make_float4(color,0)});};
   for(int j=0;j<=30;j++){
      float u=j/30.f,v=(j-1)/30.f;
      P p=sample(u);
      P across=unit(cross(sample(u+.008f)-sample(u-.008f),p-a.eye))*width*(.27f+.78f*sinf(u*kPi));
      if(j){
        put(l,-1,v);put(r,1,v);put(p+across,1,u);
        put(l,-1,v);put(p+across,1,u);put(p-across,-1,u);
      }
      l=p-across;r=p+across;
   }
}
static void draw(Art& a,const Game& g,State& s){
   const auto &b=g.stag;
   float age=b.age,k=b.scale;
   if(k<.003f)return;
   P forward=point(b.dir,0),left=cross(Z,forward);
   float out=ease(age/.46f);
   // Keep the animal's centre, not its hooves, at the point of emission.
   P goal=point(b.p,b.z)+Z*(1.70f-1.575f*k);
   P anchor=lerp(a.tip-Z*k*1.35f,goal,out);
   // On narrow landings, a small guardian hovers at wand height.
   anchor+=Z*(clamp(b.pitch*1.6f,-.106f,.182f)*out*(g.flying?0:1));
   Rig rig(anchor,forward,k,age,b.side);
   rig.pose(a.spirit);
   P chest=rig.at(vec(.27,0,1.14)),light=vec(.56,.827,1.12);
   s.shock=make_float4(chest,age);
   float life=ease(age/.32f)*ease(g.nova/.64f);
   float cast=ease(b.burst_age/.084f)*(1-ease((b.burst_age-.275f)/.49f));
   if(cast>.003f){
     a.glow(a.tip,.48,light*cast*.95f);a.glow(a.tip,.12,light*cast*3);
     for(int i=0;i<6 && age<.82f;i++){
       veil(a,[&](float u){
          float ang=i*2.4f+u*(5+i*.4f)-age*7;
          return lerp(a.tip,chest,u)+sinf(kPi*u)*(.27f*a.vt+(.026f+u*.26f)*(cosf(ang)*a.rt+sinf(ang)*a.vt));
       },.089f+.018f*i,light*cast*.64f,i);
     }
   }
   if(life<=.001f)return;
   a.glow(chest,2.03f*k,light*(life*.34f));
   a.glow(rig.at(vec(.83,0,1.78)),1.18f*k,light*life*.34f);
   for(int i=0;i<19;i++){
      float seed=i+22,phase=dice(seed)*tau;
      P root=i<4?vec(i>=2?.49:-.496,i%2?.151:-.151,.057):
             i<7?vec(.51,.39f*cosf(phase),2.36f+.25f*sinf(phase)):
             vec(-.59f+.82f*dice(seed+122),.21f*cosf(phase),1.07f+.23f*sinf(phase));
      P p=rig.at(root);
      if(i<7)a.glow(p,.38*k,light*(i<4?.52:.18)*life);
      float len=.73f+1.83f*dice(6+seed);
      veil(a,[&](float t){
         float f=phase+5*t-age*(3+seed*.05f);
         P displacement=-forward*(len*t)+left*(.30f*t*cosf(f))+
           Z*(.16f*sinf(f)*sinf(kPi*t)+(.45f*cosf(phase)+(i<4?.44f:.03f))*t);
         return p+k*displacement;
      },k*(.077f+.157f*dice(seed+7)),light*life*(i<4?.48f:i<7?.23f:.41f),seed);
   }
   float fade=1-ease((g.nova-.09f)/.71f);
   for(int i=0;i<345;i++){
      float q=dice(i+97)+age*(.48f+.41f*dice(i+4));q-=floorf(q);
      float phase=i*2.41f+q*1.8f;
      P root=vec(-.64f+1.42f*dice(i+67),cosf(phase)*.24f,.72f+1.14f*dice(i+628));
      if(i%4==0)root=vec(.55,.43f*cosf(phase),2.16f+.51f*dice(i+6));
      if(i%4==1)root=vec(i%8==1?.49:-.496,i%3?.15:-.15,.074);
      P p=rig.at(root)+k*q*(-forward*(.27f+2.41f*dice(i+8))+left*cosf(phase)*(.59f+fade)+
           Z*(.48f*sinf(phase)+fade*1.41f+.24f));
      float f=sinf(q*kPi)*life*(.27f+.91f*sq(cosf(i+age*9.2f)));
      a.glow(p,k*(.022+.063*dice(333+i)),light*f*1.39f);
      if(i%4==0)a.arc(p,p-forward*k*.059f,.0026f*k,light*f*.62f);
   }
}
// The transient starts at the attacker and is torn out behind the robe
// along the direction chosen by the simulation. It also marks nonlethal hits.
static void recoil(Art& a,P p,const Shade& e,float u,float size){
   P away=point(e.flee,0),side=cross(Z,away),light=vec(.46,.8,1.18);
   float f=ease(u/.09f)*(1-ease((u-.16f)/.72f));
   if(f<.001f||length_squared(p-a.eye)>31*31)return;
   a.glow(p-away*.33f,size*1.96f,light*f*.43f);
   for(int j=0;j<4;j++){
     float seed=j*1.571f+e.phase;
     veil(a,[&](float t){
        float h=seed+t*2.86f+u*4.6f;
        P radial=side*cosf(h)+Z*sinf(h);
        return p+size*((.28f+.55f*t+.31f*u)*radial-away*(t*(1.1f+u*1.85f)+.1f));
     },.167f*size,light*f*.86f,seed);
   }
}
} // namespace hart
