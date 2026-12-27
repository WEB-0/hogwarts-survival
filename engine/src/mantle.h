#pragma once
// Parametric tailoring. The two coordinates of each panel follow warp and weft.
// The head, sternum and wrists stay fixed to the skeleton as the hem blows free.
namespace mantle {
static inline float smooth(float a){a=clamp(a,0.f,1.f);return a*a*(3-2*a);}
static inline float fall(float a){return expf(-a*a);}
template<typename Surface>
void patch(Mesh&m,int rows,int cols,Surface fn,P tint,int mat,float damage=0,bool closed=false){
 struct Knot{P p,n,c;};
 static thread_local vector<Knot> net;
 net.resize((cols+1)*(rows+1));
 auto at=[&](int i,int j)->Knot&{return net[i*(cols+1)+j];};
 for(int i=0;i<=rows;i++)for(int j=0;j<=cols;j++)at(i,j).p=fn(float(i)/rows,float(j)/cols);
 for(int i=0;i<=rows;i++)for(int j=0;j<=cols;j++){
   P dl=at(max(0,i-1),j).p,dr=at(min(i+1,rows),j).p;
   P l=at(i,j?j-1:(closed?cols-1:0)).p,r=at(i,j==cols?(closed?1:cols):j+1).p;
   auto& v=at(i,j);P n=cross(dr-dl,r-l);
   v.n=length_squared(n)<1.e-15f?Z:normalize(n);
   if(j>0&&j<cols&&mat==PLUME){
     P out=normalize(vec(v.p.x,v.p.y-.13,.02));
     float cavity=dot((l+r)*.5-v.p,out)/(.0001f+length(r-l));
     v.c=tint*clamp(.87f-2.4f*cavity,.13f,1.27f);
   }else v.c=tint;
 }
 auto emit=[&](int i,int j){auto&v=at(i,j);m.vertex(v.p,v.n,v.c,mat);};
 for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
   float f=(i+.5f)/rows,a=(j+.5f)/cols;
   if(damage>0&&f>.39f){
     float k=sinf(28*a+4*f+damage)+.54f*cosf(38*f-13*a)+.36f*sinf(32*a+32*f)+.14f*sinf(f*96-a*121);
     if(k>1.58f-1.36f*(f-.44f))continue;
   }
   emit(i,j);emit(i+1,j);emit(i+1,j+1);emit(i,j);emit(i+1,j+1);emit(i,j+1);
 }
}
// A continuous, tapering limb with a ridge of bone beneath the cloth.
void limb(Mesh&m,P a,P b,P c,P d,float r0,float r1,float r2,P tint,int mat,int lod){
 auto curve=[&](float t){
   float h=1-t;return a*h*h*h+3*b*h*h*t+3*c*h*t*t+d*t*t*t;
 };
 auto fn=[&](float u,float v){
   P p=curve(u),axis=normalize(curve(u+.003f)-curve(u-.003f));
   P x=normalize(cross(axis,fabsf(axis.x)<.96f?X:Y)),y=cross(axis,x);
   float r=lerp(vec(r0,0,0),vec(r2,0,0),u).x+(r1-(r0+r2)*.5f)*sinf(kPi*u);
   float q=tau*v;
   r*=1.f+.064f*sinf(5*q+2*u)+.035f*sinf(4*q+41*u);
   return p+(x*cosf(q)+y*sinf(q))*r;
 };
 patch(m,lod?10:4,lod?10:6,fn,tint,mat,0,true);
}
}
void Art::wraith(P p,float t,float kind,float phase,float hit,float scale){
 using namespace mantle;
 Mesh&m=body;
 float dist=length(p-eye)/scale;
 int lod=dist<5.9f?2:dist<10?1:0;
 bool close=lod==2,near=lod>=1;
 float w=phase+t*1.83f;
 P back=normalize(vec(p.x-eye.x,p.y-eye.y,.00001f));
 float az=.325f*sinf(w*.59f)+.074f;
 back=normalize(back*cosf(az)+cross(back,Z)*sinf(az));
 P right=cross(back,Z);
 float lean=.264f+.086f*sinf(w)+(kind==1?.48f:0.f);
 float roll=.171f*sinf(phase+t*1.32f);
 P up0=Z*cosf(lean)-back*sinf(lean),trail=back*cosf(lean)+Z*sinf(lean);
 m.basis(p,(right*cosf(roll)+up0*sinf(roll))*scale,trail*scale,(up0*cosf(roll)-right*sinf(roll))*scale);
 m.flash=hit;
 P dark=vec(.009,.011,.013),cloth=vec(.025,.029,.03),silk=vec(.049,.053,.053),bone=vec(.197,.192,.171);
 if(kind==2)cloth=vec(.056,.043,.038);
 if(kind==1)cloth=vec(.027,.037,.049);
 if(kind==4)cloth=vec(.127,.031,.014);
 if(kind==3)cloth=vec(.055,.031,.056);
 float wind=1.08f*sinf(phase*4.2f)+.48f*sinf(t*1.6f+phase);
 // Waist is pinched between a narrow rib cage and the flaring train.
 auto robe=[&](float u,float a){
   float q=tau*a;
   float sleeve=.231f*fall((u-.097f)*9.8f);
   float radius=.212f+sleeve+.185f*u+.432f*u*u;
   float r=sin(q*8.0f-3.2f*u+.45f*sinf(w-u*5.13f))+.38f*sinf(q*17+u*5)+.2f*sinf(28*q-u*2.4f);
   r=radius+(.031f+.056f*u)*r;
   float fray=(.266f*sinf(5*q+phase)+.108f*cosf(q*12)+.123f*sinf(q*22)+.157f*sinf(q*9+1));
   float slip=wind*.63f*u*u+.16f*sinf(w*1.36f-6.62f*u+q*2)*u;
   return vec(r*cosf(q)+slip,r*.583f*sinf(q)+1.04f*u*u+.114f*u*sinf(4*q+2*w-7*u),.528f-2.113f*u+(fray+.162f*sin(q+w))*u*u*u);
 };
 patch(m,close?33:near?18:9,close?112:near?67:33,robe,cloth,PLUME,3.6,true);
 // The covered cranium: crown, orbital hollows, cheekbones and taut fabric over the mouth.
 auto cowl=[&](float u,float a){
   float q=a*tau;
   float round=sqrtf(max(.0001f,1.f-sq(max(0.f,1.f-u*4.58f))));
   float r=(.176f+.019f*fall((u-.227f)*8)-.043f*fall((u-.51f)*9)+.102f*smooth((u-.54f)*2.26f))*round;
   float fold=(sinf(q*10-6*u+.31f*sinf(w+q*3))+.49f*sinf(19*q+4*u)+.28f*sinf(33*q-u*11));
   float frontal=max(0.f,-sinf(q)),x=cosf(q)*r;
   float z=1.145f-.836f*u;
   float mask=frontal*frontal*frontal;
   float eye=fall((fabsf(x)-.075f)*23.f)*fall((z-.94f+fabsf(x)*.21f)*31.f);
   float nose=fall(x*24)*fall((z-.871f)*21.f);
   float mouth=sqrtf(sq(x*17.5f)+sq((z-.779f)*13.4f));
   float brow=fall((z-.976f+fabsf(x)*.19f)*44.f)*fall((fabsf(x)-.074f)*19.f);
   float jaw=fall((fabsf(x)-.107f)*29.f)*fall((z-.845f)*21.f);
   float tension=.041f*eye-.036f*nose+.099f*fall(mouth*1.24f)-.016f*fall((mouth-1)*4.3f)-.018f*brow-.027f*jaw;
   float drape=smooth((u-.18f)*2.4f);
   float hanging=mask*smooth((u-.45f)*1.83f);
   r+=fold*(.0045f+.013f*drape)*round;
   return vec(r*cosf(q)-.068f*(1-u)+.081f*mask*sin(6*u)*drape+.021f*sinf(phase+1.6f*t)*u,-.092f+.109f*u-.085f*fall((u-.437f)*6.f)+sinf(q)*(r+.029f*round)+mask*tension-.153f*hanging+.028f*drape*sinf(w+2*q+u*5),z+(.03f*sinf(7*q)+.026f*sinf(11*q)-.31f)*hanging);
 };
 patch(m,close?54:near?27:14,close?104:near?54:27,cowl,silk*1.34,PLUME,0,true);
 // Long diagonal folds running from the jaw down the breast.
 for(int j=0;j<(near?9:4);j++){
   float b=.602f+j*(near?.035f:.073f);
   auto fold=[&](float u,float v){
     float a=b+.032f*v+(.046f-.084f*u)*sinf(kPi*u);
     P r=cowl(.481f+u*.519f,a);
     r.y-=sinf(kPi*v)*(.015f+.014f*sinf(u*kPi))*smooth(u*5);
     r.z-=u*u*(.04f+.184f*dice(j+3));r.x-=.093f*u*u;
     return r;
   };
   patch(m,near?16:6,near?4:2,fold,j%2?cloth:silk,PLUME);
 }
 for(float side:{-1.f,1.f}){
   float beat=w*1.18f+side*1.25f;
   P shoulder=vec(side*.366,.006,.371);
   P elbow=vec(side*(.632f+.115f*sinf(beat)),-.157f,.046f+.148f*cosf(beat));
   float reach=.5f+.5f*sinf(beat);
   P wrist=vec(side*(.693f+.159f*cosf(beat*.87f)),-.506f-.264f*reach,.123f+.531f*reach+side*.069f);
   // Cords stand proud beneath fabric pulled over the clavicle and the upper ribs.
   limb(m,vec(side*.087,-.056,.616),vec(side*.16,-.092,.491),vec(side*.351,-.061,.45),shoulder,.072,.056,.102,silk,PLUME,near);
   if(near)for(int j=0;j<6;j++){
     float h=.327f-j*.071f;
     auto rib=[&](float f,float v){
       P q=robe((.519f-h+.067f*f-.039f*sinf(f*kPi)+v*.063f)/2.113f,.75f+side*(.028f+.214f*f));
       q.y-=.034f*sinf(kPi*v)*sinf(kPi*f);return q;
     };patch(m,11,4,rib,silk*.49,PLUME);
   }
   // The bell sleeve is joined to the arm along its entire length.
   auto arm=[&](float f){
     P p0=lerp(shoulder,elbow,f*2),p1=lerp(elbow,wrist,(f-.5f)*2);
     return lerp(p0,p1,smooth((f-.4f)*5));
   };
   auto silkTube=[&](float f,float a){
      P axis=normalize(arm(f+.002f)-arm(f-.002f)),r=normalize(cross(axis,Z)),v=cross(r,axis);
      float q=a*tau;
      float diam=.139f-.052f*f+.027f*sinf(f*39+q*3)*(.27f+.73f*f)+.013f*sinf(q*7+f*2);
      return arm(f)+(r*cosf(q)+v*sinf(q))*diam;
   };
   patch(m,close?31:near?16:7,close?29:near?15:8,silkTube,cloth,PLUME,0,true);
   auto drape=[&](float u,float f){
      P r=arm(f);float flutter=beat*1.27f-5.61f*u;
      float wr=sinf(f*33-4*u+.49f*sinf(flutter))+.33f*sinf(f*61+u*4);
      r.x+=side*(.045f*wr+.184f*u*sinf(flutter+f*3)+.126f*u);
      r.y+=-.089f+.048f*wr+.667f*u*u+.161f*u*sinf(flutter);
      r.z-=u*(.422f+.898f*f+.136f*sinf(f*17)+.079f*cosf(f*44))+.19f*u*u*sinf(f*21+beat);
      return r;
   };
   patch(m,close?22:near?12:6,close?45:near?27:12,drape,cloth,PLUME,4+side);
   for(int j=0;j<(near?6:2);j++){
      auto ribbon=[&](float u,float f){
         P q=drape(u,.975f-.113f*j-.111f*f*(1-.75f*u));q.z-=u*u*(.29f+.22f*sinf(4*j));
         q.y+=.07f+u*.12f*sinf(beat*2+j-u*5);return q;
      };
      patch(m,near?15:6,near?4:2,ribbon,j%2?dark:silk*.56,PLUME,1+j);
   }
   // The radius/ulna, fan of metacarpals, raised knuckles, tapered nails.
   P hand=wrist+vec(.01*side,-.158,.024);
   limb(m,wrist,lerp(wrist,hand,.46),hand,hand-Y*.046,.056,.058,.075,bone*.53,BONE,near);
   m.ell(hand,vec(.101,.097,.051),bone*.58,BONE,near?15:7,near?9:4);
   if(near){
      m.ell(wrist,vec(.061,.072,.058),bone*.38,BONE,10,7);
      for(int j=0;j<4;j++){
        float f=(j-1.5f)*.04f;
        limb(m,wrist+vec(f*.7f,0,-.04),hand+vec(f,.061,-.052),hand+vec(f,-.068,-.05),hand+vec(f,-.072,.013),.014,.015,.018,bone*.71,BONE,true);
      }
   }
   for(int j=0;j<5;j++){
      bool thumb=j==4;float a=(j-1.47f)/1.5f;
      float open=.043f*sinf(beat+1.451f*j);
      P joint=hand+vec(side*(thumb?-.071f:a*.081f),thumb?.024f:-.058f,thumb?-.016:.004f-.009f*a);
      P k=joint+vec(side*(thumb?-.079f:.053f*a),thumb?-.096f:-.119f+.029f*abs(a),thumb?-.051:.031f-.035f*a+open);
      P end=k+vec(side*(thumb?-.029f:a*.043f),thumb?-.066f:-.091f+.022f*abs(a),thumb?-.045:-.059f+.031f*sinf(j+beat));
      P tip=end+vec(side*(thumb?.021f:-.009f),-.038f,-.071f+open*.42);
      float r=thumb?.0265f:.024f-.002f*a;
      if(near){
        limb(m,wrist,hand+up(.054),joint+Y*.04+up(.014),joint,.008,.012,.016,bone*.79,BONE,false);
        m.ell(joint,vec(.025,.031,.026),bone*.71,BONE,9,5);
        limb(m,hand+Y*.037,joint+Y*.051,joint+Y*.029,joint,.031,.028,r,bone*.74,BONE,close);
        limb(m,joint,lerp(joint,k,.33),lerp(joint,k,.8)+Z*.019,k,r,r*.69,r*.94,bone,BONE,close);
        m.ell(k,vec(r*1.03,r*1.1,r),bone*.82,BONE,9,5);
        limb(m,k,k-Y*.045+Z*.01,lerp(k,end,.69),end,r*.92,r*.59,r*.8,bone*.84,BONE,close);
        m.ell(end,vec(r*.76,r*.83,r*.78),bone*.74,BONE,8,4);
        limb(m,end,end-Y*.018,tip+Z*.026,tip,r*.79,r*.57,r*.34,bone*.74,BONE,close);
        limb(m,tip+Z*.029-Y*.011,tip-Y*.015,tip-Z*.029,tip-Z*.038+Y*.014,.011,.006,.0004,bone*.27,BONE,close);
        if(close)for(int i=0;i<3;i++){
          P p=k+normalize(end-k)*(.012f+i*.006f);
          m.ell(p,vec(r*.87f,r*.8f,r*.85f),bone*(.64f+i*.05f),BONE,8,5);
        }
      }else{
        m.cone(joint,k,r,r*.86,bone,BONE,5,false);m.cone(k,end,r*.88,r*.76,bone,BONE,5,false);
        m.cone(end,tip,r*.81,.003,bone*.79,BONE,5,false);
      }
   }
 }
 // Ragged tapered tails split from the robe and elongate in the slipstream.
 int strips=close?29:near?21:12;
 for(int j=0;j<strips;j++){
   float base=(j+.203f)/strips,salt=phase+9.34f*j,extent=.71f+dice(j+phase)*1.71f;
   float start=.38f+.31f*dice(j*13.5f+phase);
   float width=(.78f+dice(j*.31f+phase)*1.11f)/strips;
   auto strip=[&](float u,float v){
     float a=base+(v-.5f)*width*(1.f-.94f*u*u);
     P b=robe(start,a);float f=t*3.26f+salt-7.26f*u;
     float slip=cosf(tau*a);
     b.x+=wind*.71f*u*u+.459f*slip*u+.22f*u*sinf(f)+.065f*sinf(f*1.91f)*u;
     b.y+=u*extent*(.17f+.843f*u)+.176f*u*cosf(f)+.041f*sinf(v*tau);
     b.z-=u*extent*(.831f-.231f*u)+.163f*u*sinf(f*1.3f)+.126f*(v-.5f)*u;
     return b;
   };
   patch(m,close?24:near?13:7,close?6:near?3:1,strip,cloth*(.52f+.91f*dice(j+.1f)),PLUME,j+.7f);
 }
 // Thin remnants streaming clear of the denser mid-weight panels.
 if(near)for(int j=0;j<(close?23:10);j++){
    float a=.097f+j*.457f;
    float side=cosf(a*tau)>0?1:-1;
    float seed=dice(phase+j*3.725);
    auto shred=[&](float u,float v){
       P r=robe(.49f+.23f*seed,a);
       float theta=2*t+phase+j*3.54f-u*7.2f;
       r+=vec((wind*.53f+side*.58f)*u+.24f*u*sinf(theta),u*(.88f+seed*1.23f),-u*(.79f+.63f*seed)+.21f*u*cosf(theta));
       r+=vec(cosf(theta),sinf(theta),sinf(theta*1.3f))*((v-.5f)*(.051f+.058f*seed)*(1-.93f*u*u)+.021f*u*cosf(3*theta));
       return r;
    };
    patch(m,close?31:12,close?3:1,shred,j%2?dark:cloth,PLUME,2+j);
 }
 m.flash=0;m.basis();
 if(shadowCount<16)shadows[shadowCount++]=F{p.x,p.y,scale*.91f,1};
 if(kind==3)glow(p+up(.51f),2.12,vec(.176,.023,.265));
}
