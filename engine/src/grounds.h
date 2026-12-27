#pragma once
// The two real doorways sit on the west face. Units in metres, heights match paths::terrace.
struct Grounds:Castle{
 using Castle::Castle;
 enum{ROOF=53,LAKE=54,SKYLINE=55,CRAG=56,GRASS=57,FIR=58,LAND=59,WINDOW=60,PLANK=61,BANK=62,POOL=63};
 void brazier(P q,float h=1.62){
   m.cone(q-Z*.12,q+Z*.39,.42,.323,ivory,BASE,8);
   rod(q+Z*.36,q+Z*(h-.13),.14,STEEL);
   for(float z:{.38f,.52f,h-.44f})rod(q+Z*z,q+Z*(z+.069),.232,GILT);
   lamp(q+Z*h,1.14);
 }
 void lancet(P p,P r,P facing,float w,float h){
    P a=p+facing*.05;
    m.quad(a-w*r,a+w*r,a+w*r+Z*h,a-w*r+Z*h,ivory,WINDOW);
    m.tri(a-w*r+Z*h,a+w*r+Z*h,a+Z*(h+1.6*w),ivory,WINDOW);
    for(float s:{-1.f,1.f}){
       P q=a+facing*.03+r*w*s;
       rod(q,q+Z*h,.082,LIME,6);rod(q+Z*h,a+Z*(h+1.66*w)+facing*.03,.088,LIME,6);
    }
    rod(a+facing*.03,a+facing*.03+Z*(h+1.6*w),.058,STEEL,5);
    slab(a,r*(2*w+.33),facing*.41,Z*.14,LIME);
 }
 void bartizan(P base,float radius,float h,float roof){
   m.cone(base-Z*3,base+Z*h,radius*1.048,radius,ivory,MASON,16);
   for(float z:{.13f,.8f,h*.52f,h-2.32f,h-2.04f,h-.37f,h-.04f}){
     m.cone(base+Z*z,base+Z*(z+.23),radius+.11,radius+.26,ivory,LIME,16);
   }
   for(int i=0;i<8;i++){
     P d=rot((i+.25)*tau/8),u=cross(Z,d);
     P q=base+d*radius;
     lancet(q+Z*(h-5.61f),u,d,.38,2.14);
     if(h>12)lancet(q+Z*(h*.5-3.76),u,d,.35,2.41);
     rod(q+Z*(h-.29),q+Z*(h+1.11),.11,LIME);
   }
   P q=base+Z*h;
   m.cone(q,q+Z*roof,radius*1.28,.07,ivory,ROOF,24);
   rod(q+Z*roof,q+Z*(roof+1.41),.056,STEEL,6);
   m.ell(q+Z*(roof+.43),vec(.173,.173,.26),ivory,GILT,10,6);
 }
 void doors(){
    P origin=vec(-28,-45,0);
    // Dressed stone facade with a real opening on both floors of the west apron.
    for(auto interval:{V{-84,-67},V{-61,-38},V{-32,9}}){
       float span=interval.y-interval.x;
       P q=vec(-27.96,(interval.x+interval.y)*.5,-.08);
       wall(q,Y,span,9.34,.43,MASON);
       for(float z:{.21f,.74f,7.33f,8.19f})wall(q-X*.24+Z*z,Y,span,.19,.32,LIME);
       int n=int(span/5.4);
       for(int i=0;i<n;i++){
          P v=q-X*.26+Y*(span*((i+.5)/n-.5));
          lancet(v+Z*2.1,Y,-X,.83,3.17);
          column(v+Y*(span/(2*n)),.31,8.73);
       }
    }
    wall(origin+Y*7.5+Z*9.21,Y,93,6.33,.68,MASON);
    for(float z:{8.86f,9.02f,14.62f,15.45f})wall(origin+Y*7.5+Z*z,Y,93,.32,1.02,LIME);
    for(int i=0;i<16;i++){
       P a=vec(-28.4,-81+5.8*i,10.04);
       for(float side:{-1.f,1.f})lancet(a+Y*side*.75,Y,-X,.54,2.92);
       brick(a+Y*2.9+Z*5.83,.93,1.27,1.33,LIME);
    }
    // Continuous low plinth beneath the skyline.
    brick(vec(51,-49,9.32),157,273,.62,64);
    for(float y:{-35.f,-64.f}){
       P p=vec(-28.32,y,0);
       wall(p+Z*7.48,Y,6.,2.1,.52,BASE);
       arch(p+Z*4.65,Y,3,2.92,.341);
       arch(p-X*.07+Z*4.64,Y,2.71,2.71,.144,LIME);
       for(float s:{-1.f,1.f}){
          P q=p+Y*3.29*s;
          column(q,.48,4.69);torch(q+Z*3.36,-X);
          tapestry(q+Y*s*1.66-X*.13+Z*2,Y,-X,y< -50?0:1);
          P leaf=p+X*.83+Y*s*2.89;
          wall(leaf,X,1.98,4.51,.21,OAK);
          for(float h:{.42f,1.46f,3.96f})wall(leaf-Y*s*.114+Z*h,X,1.98,.11,.07,STEEL);
       }
    }
 }
 void pine(P root,float h,float seed){
    m.cone(root,root+Z*h*.965,h*.024,.023,ivory,EBONY,8);
    // Whorls of drooping branches, with pairs of cut-out needle sprays.
    for(int i=0;i<16;i++){
       float u=i/16.f,rad=h*.206*(1-u*.78)*(1+.25*dice(seed+i));
       P q=root+Z*(h*(.17+.79*u));
       for(int j=0;j<8;j++){
          float a=j*tau/8.f+seed+i*1.661f,random=dice(seed*19+23*i+j);
          P d=rot(a),r=cross(Z,d);
          P v=d*rad*(.88+.35*random)+Z*h*(-.119f+.124*u+.084*random);
          float width=rad*(.61+.37*random);
          for(float tilt:{-.76f,.76f}){
             P across=(r+Z*tilt)*width;
             P st=q-.076*v,en=q+v*1.17;
             P n=normalize(cross(across,v));
             float f=(.48+.52*random)*(.56+.57*u);
             auto emit=[&](float x,float y){m.vertex(lerp(en,st,y)+across*(2*x-1),n,vec(x,y,f),65);};
             emit(0,0);emit(1,0);emit(1,1);emit(0,0);emit(1,1);emit(0,1);
          }
       }
    }
 }
 void pedestal(P q,int j){
    m.cone(q,q+Z*.36,2.23,2.12,ivory,BASE,20);
    m.cone(q+Z*.36,q+Z*.48,2.22,2.22,ivory,LIME,20);
    m.cone(q+Z*.48,q+Z*.53,2.08,2.09,ivory,GRASS,20);
    pine(q+Z*.49,5.42+.92*dice(j),j);
    for(int i=0;i<46;i++){
       float t=tau*i/46;
       P p=q+rot(t)*(1.31f+.32f*dice(j+i))+Z*.63;
       m.ell(p,vec(.38,.42,.29+.27*dice(i+2)),vec(.093,.18,.058)*(.6+.55*dice(i)),FIR,6,4);
    }
 }
 void cloister(){
    deck(vec(-46,-45,0),X*36,Y*58);
    brick(vec(-46,-45,-9.91),36,58,19.8,BASE);
    for(float y:{-35.f,-64.f}){
       for(float s:{-1.f,1.f}){
          P l=vec(-63.63,y+3.49*s,0);
          column(l,.53,5.4);torch(l+Z*3.,X);
          m.cone(l+Z*5.36,l+Z*8.22,.84,.06,ivory,ROOF,10);
       }
       arch(vec(-63.63,y,5.22),Y,3.46,2.53,.29);
    }
    int j=0;
    for(float x:{-37.f,-55.f})for(float y:{-24.f,-48.f})pedestal(vec(x,y,0),++j);
    for(float y:{-16.f,-74.f}){
       P p=vec(-28,y,0);
       if(y> -40){
          for(float d:{-1.f,1.f}){
             P mid=p-X*18+X*11.1*d;
             wall(mid,X,13.8,1.03,.73,BASE);
             wall(mid+Z*1.02,X,13.8,.23,.98,LIME);
             P post=p-X*18+X*4.41*d;
             column(post,.32,4.41);torch(post+Z*3.09,-Y);
             pennant(post+Z*10.45,X*d,2.51,d>0?0:1);
          }
          arch(p-X*18+Z*4.27,X,4.37,3.05,.298);
          for(int i=0;i<4;i++){
             P q=p-X*18+X*(i-1.5)*1.44-Y*.71+Z*8.16;
             m.quad(q-X*.65,q+X*.65,q+X*.65-Z*1.06,q-X*.65-Z*1.06,house(i),FABRIC);
             m.tri(q-X*.65-Z*1.06,q+X*.65-Z*1.06,q-Z*1.61,house(i,true),FABRIC);
          }
       }else{
          wall(p-X*18,X,36,1.03,.73,BASE);
          wall(p-X*18+Z*1.02,X,36,.23,.98,LIME);
       }
       for(int k=0;k<6;k++){
          P q=p-X*(6*k+3);
          if(y< -40||(k!=2&&k!=3))arch(q+Z*4.66,X,2.99,2.77,.22);
          slab(q+Z*7.54,X*6.08,Y*1.32,Z*.62,BASE);
          if(y> -40&&k==2)continue;
          P c=q-X*3;column(c,.383,4.78);
          if(k%2==0)torch(c+Z*2.95,y> -40?-Y:Y);
          brick(c+Z*8.35,1.12,1.22,1.26,LIME);
       }
       bartizan(p-X*35.5,2.63,y< -50?12.1:15.8,8.74);
       bartizan(p-X*1.4,3.27,y< -50?21.5:18.2,12.5);
    }
    for(auto seg:{V{-74,-67.36},V{-60.64,-38.36},V{-31.64,-16}}){
       P q=vec(-63.83,(seg.x+seg.y)*.5,0);
       wall(q,Y,seg.y-seg.x,1.05,.67,MASON);
       wall(q+Z*1.01,Y,seg.y-seg.x,.16,.96,LIME);
       for(float y=seg.x+1.9;y<seg.y-.6;y+=3.48)brick(vec(-63.83,y,1.39),.79,1.08,.55,BASE);
    }
    for(float h:{-.59f,-1.38f,-6.9f,-7.21f})wall(vec(-64,-45,h),Y,58,.24,.72,LIME);
 }
 void descent(float y){
    for(float x:{-64.f,-94.f}){
       float base=x< -90?-9:0;
       P p=vec(x,y,base);
       // 48 shallow steps per flight; continuous stone stringers fill the underside.
       for(int i=0;i<48;i++){
          P q=p-X*(.5*i+.25)-Z*(.1875*(i+1));
          brick(q-Z*.24,.506,7.42,.48,MASON);
          brick(q-Z*.051,.546,7.53,.102,LIME);
       }
       for(float side:{-1.f,1.f}){
          P q=p+Y*side*3.48;
          slab(q-X*12-Z*4.47,X*24+Z*9,Y*.46,Z*1.53,BASE);
          slab(q-X*12-Z*3.64,X*24+Z*9,Y*.57,Z*.19,LIME);
          for(int i=0;i<4;i++){
             P k=q-(X*6+Z*2.25)*(i+.5);
             brick(k-Z*1.09,.76,.73,4.41,MASON);
             brazier(k+Z*.98,1.27);
          }
       }
       slab(p-X*12-Z*5.23,X*24+Z*9,Y*7.44,Z*.86,BASE);
    }
    brick(vec(-91,y,-9.35),6.025,7.51,.7,BASE);
    deck(vec(-91,y,-8.994),X*6,Y*7.48);
    rail(vec(-94,y+(y< -45?-3.5:3.5),-9),vec(-88,y+(y< -45?-3.5:3.5),-9),13);
    for(float s:{-1.f,1.f}){
       column(vec(-91,y+s*2.98,-21),.68,11.81);
       for(int i=0;i<6;i++){
          P root=vec(-68-i*8,y+2.91*s,-23);
          float h=19.4f-3*i+(i>=3?2.25f:0.f);
          column(root,.59,h+.61);
          if(i<5)arch(root-X*4+Z*(h-4.6),X,4,3.29,.427,BASE);
       }
    }
 }
 void jetty(float y,int length){
    for(int i=0;i<length*2;i++){
       float width=(i>=34?11.3f:5.82f);
       brick(vec(-139.22-i*.5,y,-18.155),.484,width,.308,PLANK);
    }
    for(float d:{-1.f,1.f}){
       P p=vec(-139.22,y+2.74*d,-18);
       for(int i=0;i<length;i+=4){
          P q=p-X*(i+.26);
          if(i>=17)q+=Y*(d*2.74);
          rod(q-Z*2.26,q+Z*.82,.174,OAK,9);
          for(int k=0;k<5;k++)rod(q+Z*(.534+.044*k),q+Z*(.572+.044*k),.213,GILT,9);
          if(i==0||i==12||i==24)lamp(q+Z*1.16,.86);
       }
    }
 }

 void shore(){
    brick(vec(-128.5,-46.5,-19.51),21.02,96,3.02,BANK);
    for(int i=0;i<412;i++){
       float y=-97+101*dice(i*8+24);
       float x=-139.57-1.19*dice(i+88);
       if(fabs(y+35)<3.35||fabs(y+64)<3.35)continue;
       float r=.14+1.09*sq(dice(i+7));
       m.ell(vec(x,y,-18.65+r*.34),vec(r,.69*r,.83*r),ivory,CRAG,7,4);
    }
    for(float y:{-35.f,-64.f}){
      jetty(y,y< -50?15:26);
      for(float s:{-1.f,1.f})brazier(vec(-118.03,y+3.79*s,-18),2.18);
    }
    // Exposed rock spur, tree line and a pair of stone landings.
    for(float side:{-1.f,1.f}){
       for(int i=0;i<54;i++){
          float y=(side<0?-98.f:5.f)+side*15*dice(i+33);
          float x=-137+72*dice(i+55);
          if(side>0&&(x> -83||fabs(x+128)<11))continue;
          float h=clamp(16+(x+69)*.225f+3*dice(i),1.f,18.f);
          m.ell(vec(x,y,-20.),vec(7.,6.8,h+3),ivory,CRAG,9,7);
          pine(vec(x,y,-18+h*.69),6+10*dice(i),i+side);
       }
    }
    for(int i=0;i<184;i++){
       float y=-93+95*dice(14+i),x=-113+47*dice(i+71);
       if(y> -8&&x> -77)continue;
       if(y< -42&&y> -56&&x> -92)continue;
       float slope=clamp(18+(x+64)*.375f,1.5f,18.f);
       float h=slope*(.51+.39*dice(i))+.89;
       if(fabs(y+35)<8.7||fabs(y+64)<8.7||fabs(x+91)<7&&y< -33&&y> -66)continue;
       m.ell(vec(x,y,-21),vec(6.,4.91,h+3),ivory,CRAG,9,6);
       pine(vec(x,y,-18+h*.85),6+10*dice(i+68),i);
    }
    for(int i=0;i<61;i++){
       float y=-96+100*dice(110+i),x=-115+5.87*dice(i+131);
       if(fabs(y+35)<7.6||fabs(y+64)<7.6)continue;
       m.ell(vec(x,y,-18.29),vec(2.75+.95*dice(i),3.01,1.9+2.5*dice(i+27)),ivory,CRAG,7,6);
       pine(vec(x,y,-16),6+10*dice(27+i),i);
    }
    for(int i=0;i<4900;i++){
       float y=-94+95*dice(i+673),x=-138.87+20*dice(i*3+4);
       if(fabs(y+35)<3||fabs(y+64)<3)continue;
       if(x> -136&&x< -121&&dice(i+57)<.946)continue;
       P q=vec(x,y,-18.04),r=rot(i*17.51)*.061;
       for(int k=-1;k<=1;k++){
           P p=q+r*k;
           m.tri(p-r,p+r,p+Z*(.15+.36*dice(i*7+k))+r*k*1.41,vec(.073,.155,.084),FIR);
       }
    }
    for(float y:{-92.f,-19.f,-2.f,-52.f,-81.f})brazier(vec(-118.25,y,-18.),2.52);
 }
#include "pitch.h"
#include "island.h"
 void build(){
   doors();cloister();
   for(float y:{-35.f,-64.f})descent(y);
   brick(vec(-91,-49.5,-9.39),6.45,21.55,.78,BASE);
   deck(vec(-91,-49.5,-8.99),X*6.49,Y*21.52);
   for(float x:{-94.02f,-87.98f}){
      rail(vec(x,-60.8,-9),vec(x,-38.21,-9),51);
      for(int i=0;i<3;i++){
        P q=vec(x,-42.3-i*7.19,-14.32);
        arch(q,Y,3.64,4.45,.42,BASE);
        column(q+Y*3.6-Z*7,.523,7.22);
        brazier(q+Z*5.29,1.95);
      }
   }
   shore();
   a.pitchStart=m.v.size();stadium();a.pitchEnd=m.v.size();
   // Deform each rock consistently at shared vertices.
   for(size_t i=a.indoor;i<a.pitchStart;i++)if(m.v[i].p.w==float(CRAG)){
     auto& p=m.v[i].p;
     p.z+=.28*sinf(2.15*p.x+.97*p.y)+.21f*sinf(3.54f*p.y+1.147f*p.z);
     p.x+=.25*sinf(2.52*p.y+p.z);p.y+=.19*cosf(p.x*5.06+p.z);
   }
   island();
   // The lake and mountains are visible through both west gates.
   m.quad(vec(-3400,-3400,-18.77),vec(3400,-3400,-18.77),vec(3400,3400,-18.77),vec(-3400,3400,-18.77),ivory,LAKE);
   m.box(vec(0,0,0),X*4200,Y*4200,Z*4200,ivory,SKYLINE);
 }
};
