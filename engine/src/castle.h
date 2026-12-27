#pragma once
// All lengths here and in paths.rs are in metres. +Y points toward the high table.
struct Castle{
 Art&a;Mesh&m;
 enum{MASON=20,LIME=21,BASE=22,OAK=24,EBONY=25,GILT=26,WAX=31,FLAME=32,RED=33,GREEN=34,BLUE=35,SAFFRON=36,GLAZE=42,STEEL=43,SKY=44,SLATE=30,ENAMEL=49,GLASS=50,BOOK=51,VELVETRUG=52};
 Castle(Art&art):a(art),m(art.stage){}
 void slab(P c,P x,P y,P z,int mat,P tint=ivory){m.box(c,x*.5f,y*.5f,z*.5f,tint,mat);}
 void brick(P c,float w,float d,float h,int mat){slab(c,X*w,Y*d,Z*h,mat);}
 void rod(P p,P q,float r,int mat,int n=8){m.cone(p,q,r,r,ivory,mat,n,false);}
 void wall(P p,P u,float length,float h,float thickness,int mat){
   slab(p+Z*(h*.5),u*length,cross(u,Z)*thickness,Z*h,mat);
 }
 void deck(P p,P u,P v){
   m.quad(p-u*.5-v*.5,p+u*.5-v*.5,p+u*.5+v*.5,p-u*.5+v*.5,ivory,SLATE);
 }
 void arch(P origin,P r,float width,float crown,float thick,int mat=LIME){
   P d=normalize(cross(r,Z));
   for(float side:{-1.f,1.f}){
      auto curve=[&](float t){return origin+r*(width*side*(1.24f*cosf(1.376f*t)-.24f))+Z*crown*sinf(1.376f*t);};
      for(int k=0;k<15;k++){
         P p=curve(k/15.f),q=curve((k+1)/15.f);
         rod(p,q,thick,mat);rod(p+d*thick*.76f-Z*thick*.49f,q+d*thick*.76f-Z*thick*.49f,thick*.28,GILT,5);
      }
   }
 }
 void column(P p,float r,float height){
    rod(p,p+Z*height,r,MASON,12);
    for(int i=0;i<6;i++){P off=rot(i*tau/6)*r;rod(p+off+Z*.43,p+off+Z*(height-.42),r*.167,LIME,6);}
    for(int j=0;j<2;j++){
      P b=p+Z*height*j,d=j?-Z:Z;
      m.cone(b,b+d*.31,r*1.58,r*1.37,ivory,BASE,10);
      m.cone(b+d*.31,b+d*.51,r*1.47,r*.99,ivory,LIME,10);
      rod(b+d*.32,b+d*.383,r*1.55,GILT,12);
    }
 }
 void lamp(P p,float scale=1){
    m.cone(p-Z*.51*scale,p-Z*.13*scale,.095*scale,.276*scale,ivory,EBONY,10);
    rod(p-Z*.164*scale,p-Z*.084*scale,.282*scale,GILT,12);
    for(int j=0;j<4;j++){
       P q=p+rot(j*tau/4)*.124*scale-Z*.102*scale;
       float h=.23+.246*dice(j+p.x);
      m.cone(q,q+Z*scale*.139,.054*scale,.106*scale,ivory,FLAME,8);
      m.cone(q+Z*.138*scale,q+Z*scale*h+X*(scale*.052*cosf(j*8.)),.106*scale,.001,ivory,FLAME,8);
    }
    a.beacons.push_back(make_float4(p+Z*.11*scale,scale));
 }
 void torch(P p,P face){
    P c=p+face*.49;
    rod(p-Z*.91,c-Z*.2,.063,STEEL);rod(p-Z*.12,c-Z*.33,.045,GILT);
    lamp(c,.88);
 }
 void runner(P p,P u,float span,float width,P color){
    P across=cross(u,Z);
    slab(p+Z*.011,u*span,across*width,Z*.021,VELVETRUG,color);
    for(float side:{-1.f,1.f}){
       for(float offset:{.066f,.163f})slab(p+across*side*(width*.5-offset)+Z*.026,u*span,across*(offset<.1?.034:.013),Z*.007,GILT);
    }
 }
 void pane(P origin,P r,P n,float half,float h,bool fancy){
    P base=origin+n*.043;
    float top=h*.73;
    m.quad(base-r*half,base+r*half,base+r*half+Z*top,base-r*half+Z*top,vec(.45,.72,.92),GLASS);
    for(float side:{-1.f,1.f}){
       P prev=base+r*(side*half)+Z*top;
       for(int k=1;k<=14;k++){
          float t=k/14.f;
          P q=base+r*side*half*(1.24*cosf(1.376*t)-.24)+Z*(top+(h-top)*sinf(1.376*t));
          m.tri(base+Z*top,prev,q,vec(.42,.72,.92),GLASS);prev=q;
       }
       rod(base+r*half*side+n*.08,base+r*half*side+n*.08+Z*top,.12,LIME);
    }
    arch(base+Z*top+n*.1,r,half,h-top,.136);
    slab(base+n*.08,r*(half*2+.58),n*.56,Z*.19,LIME);
    for(int k=-2;k<=2;k++){
       P f=base+r*(k*half/3)+n*.091;
       rod(f,f+Z*(top+(h-top)*(.96-.18*abs(k))),k==0?.049:.027,STEEL,5);
    }
    for(float t=.97;t<top;t+=1.03)rod(base-r*half+n*.06+Z*t,base+r*half+n*.06+Z*t,.031,STEEL,5);
    if(fancy){
       P o=base+Z*(top-.15)+n*.18;
       m.ring(o,r*.61*half,Z*.61*half,.069,ivory,GILT,48);
       for(int j=0;j<8;j++){
          P dir=r*cosf(j*tau/8)+Z*sinf(j*tau/8);
          m.ring(o+dir*.435*half,r*.156*half,Z*.156*half,.04,ivory,LIME,17);
       }
    }
 }
 void rose(P p,P r,P face,float radius){
   auto at=[&](float a,float R){return p+(r*cosf(a)+Z*sinf(a))*R;};
   for(int j=0;j<16;j++){
     float t=j*tau/16;
     P dir=at(t,1)-p,perp=at(t+kPi*.5,1)-p;
     P center=p+dir*radius*.772f;
     for(int k=0;k<10;k++){
       P x=at(t+k*tau/160,radius),y=at(t+(k+1)*tau/160,radius);
       m.tri(p,x,y,j%2?vec(.255,.49,.88):vec(.114,.26,.77),GLASS);
     }
     for(int k=0;k<12;k++){
       auto petal=[&](float f){return p+dir*(radius*(.392+.239*cosf(f)))+perp*radius*.081*sinf(f)+face*.028;};
       P x=petal(k*tau/12),y=petal((k+1)*tau/12);
       m.tri(p+dir*radius*.392+face*.028,x,y,vec(.88,.332,.071),GLASS);
       rod(x+face*.027,y+face*.027,.034,GILT,5);
     }
     m.ring(center+face*.083,r*radius*.139,Z*radius*.139,.103,ivory,LIME,18);
     rod(at(t,.09*radius)+face*.089,at(t,radius)+face*.089,.046,BASE);
   }
   for(float t:{.148f,.61f,.918f,1.f,1.047f}){
     m.ring(p+face*.128,r*radius*t,Z*radius*t,.152,ivory,t>1||t<.2?GILT:LIME,90);
   }
 }
 void rail(P from,P to,int posts,bool bright=false){
   auto dir=normalize(to-from);
   for(float h:{.12f,.91f,1.065f}){
      P off=Z*h;
      rod(from+off,to+off,h>.99?.096:.049,h>.99?OAK:GILT);
   }
   for(int i=0;i<=posts;i++){
      float t=i/float(posts);P p=lerp(from,to,t);
      bool master=i%6==0||i==posts;
      float width=master?.117f:.039f;
      rod(p,p+Z*1.09,width,master?BASE:STEEL);
      m.cone(p+Z*.31,p+Z*.55,width*.74,width*1.79,ivory,GILT,6,false);
      m.cone(p+Z*.55,p+Z*.79,width*1.79,width*.74,ivory,GILT,6,false);
      if(master){
        rod(p+Z*.885,p+Z*.986,.144,GILT);
        m.ell(p+Z*1.19,vec(.128,.128,.158),ivory,bright?GILT:LIME,8,5);
      }
   }
 }
 void flight(P p,P d,float length,float width,float total,int steps,bool moving){
   P r=cross(d,Z);
   float h=total/steps,f=length/steps;
   for(int j=0;j<steps;j++){
      P q=p+d*((j+.5f)*f)+Z*(j+1)*h;
      slab(q-Z*.211,d*(f+.003),r*width,Z*.422,BASE);
      slab(q-Z*.039,d*(f+.044),r*(width+.089),Z*.078,LIME);
      P velvet= moving?vec(.24,.014,.027):vec(.015,.071,.118);
      float strip=width*.55;
      slab(q+Z*.012,d*(f+.042),r*strip,Z*.02,VELVETRUG,velvet);
      slab(q-d*(f*.5+.027)-Z*(h*.5),d*.012,r*strip,Z*(h+.019),VELVETRUG,velvet);
      for(float a:{-1.f,1.f})slab(q+Z*.026+r*(a*(strip*.5-.068)),d*(f+.042),r*.033,Z*.008,GILT);
      rod(q+d*(f*.46)+Z*.033-r*(strip*.54),q+d*(f*.46)+Z*.033+r*(strip*.54),.024,GILT,6);
   }
   for(float s:{-1.f,1.f}){
     P off=r*(s*(width*.5-.127));
     P a=p+off,b=a+d*length+Z*total;
     rail(a,b,steps+2,true);
     rod(a-Z*.13,b-Z*.13,.205,OAK);
     rod(a-Z*.319,b-Z*.319,.067,GILT);
   }
   slab(p+d*length*.5+Z*(total*.5-.27),d*length+Z*total,r*(width-.38),Z*.18,OAK);
 }
 void stair(int index){
   size_t begin=m.v.size();
   P p=vec(0,-64,7.2*index);
   // End shoes ride on the annulus. Treads overlap the coping at both ends.
   for(float side:{-1.f,1.f}){
     P q=p+Y*side*10.75+Z*(side>0?0.:7.2);
     brick(q-Z*.19,4.25,1.07,.38,BASE);
     brick(q+Y*side*.32+Z*.019,4.18,.55,.05,LIME);
     for(float x:{-1.77f,1.77f}){
        P b=q+X*x;
        m.cone(b-Z*.44,b-Z*.06,.37,.305,ivory,GILT,18);
        P edge=p+X*x+Z*2.77;
        rod(edge,b-Z*.34,.194,OAK);
        rod(edge-Z*.12,b-Z*.53,.061,GILT);
        for(int k=1;k<=8;k++){
          float u=k/9.f;
          P bottom=lerp(edge,b-Z*.37,u);
          float z=3.6-side*max(0.f,(10.75f*u-1)*.36f);
          rod(bottom,bottom+Z*(p.z+z-.16f-bottom.z),.087,BASE,6);
        }
     }
   }
   brick(p+Z*2.976,4.35,2.19,.52,BASE);
   brick(p+Z*2.804,4.43,2.23,.114,GILT);
   flight(p+Y*11,-Y,10,4.26,3.6,20,true);
   flight(p-Y+Z*3.6,-Y,10,4.26,3.6,20,true);
   brick(p+Z*3.38,4.26,2.02,.44,BASE);
   runner(p+Z*3.6,Y,2,2.343,vec(.26,.012,.018));
   for(float s:{-1.f,1.f}){
      rail(p+Z*3.6+X*(2*s)-Y,p+Z*3.6+X*(2*s)+Y,5);
      for(float y:{-10.83f,10.83f,-.92f,.92f}){
         P q=p+X*2*s+Y*y+Z*(y>2?.25:y< -2?7.3:3.88);
         rod(q,q+Z*1.39,.082,GILT,8);
         m.ell(q+Z*1.48,vec(.109,.109,.155),vec(.161,.78,1.11),LUMEN,10,7);
      }
   }
   for(size_t j=begin;j<m.v.size();j++)m.v[j].n.w=-(index+1);
 }
 // A vaulted walkway can run along either axis. Window openings sit inside the dressed wall.
 void aisle(P from,P d,float dist,float half,int bays,int theme,bool incline=false){
    P r=cross(d,Z);float rise=incline?7.2f:0.f;
    P step=d*dist+Z*rise;
    P center=from+step*.5;
    if(incline)flight(from,d,dist,5.84,rise,40,false);
    else{
      deck(center,d*dist,r*(half*2));
      runner(center,d,dist,half*.82,theme==0?vec(.261,.017,.026):theme==1?vec(.006,.089,.075):vec(.031,.054,.149));
    }
    for(float s:{-1.f,1.f}){
       P c=center+r*s*(half+.215);
       slab(c+Z*4.73,step,r*.43,Z*9.7,MASON);
       for(float h:{.31f,.79f,4.99f,5.37f}){
          slab(c+Z*h-r*s*.24,step,r*.25,Z*(h==.31f?.52:.14),h==5.37f?GILT:LIME);
       }
       for(int k=0;k<14;k++){
         auto edge=[&](float t){return from+r*(s*half*(1.24*cosf(t*1.376)-.24))+Z*(5.34+3.66*sinf(t*1.376));};
         P a=edge(k/14.f),b=edge((k+1)/14.f);
         m.quad(a,b,b+step,a+step,ivory,BASE);
       }
    }
    for(int i=0;i<=bays;i++){
       P p=from+step*(float(i)/bays);
       arch(p+Z*5.29,r,half-.31,3.37,.274);
       for(float s:{-1.f,1.f}){
          P q=p+r*(s*(half-.248f));column(q-Z*(incline?.28:0),.285,5.43+(incline?.28f:0.f));
          if(i<bays){
            P v=p+step*(.5f/bays)+r*(s*half);
            if(incline||s>0||theme!=0)pane(v+Z*(incline?1.31:.98),d,-r*s,min(1.57f,dist/bays*.329f),4.01,true);
            else tapestry(v-r*s*.094+Z*1.26,d,-r*s,i+theme);
          }
          if(i<bays||incline)torch(q-r*s*.22+Z*2.83,-r*s);
       }
    }
    rod(from+Z*8.86,from+step+Z*8.86,.148,GILT);
 }
 void tapestry(P p,P r,P n,int k){
    int col=RED+k%4;
    for(int j=0;j<16;j++){
       auto point=[&](int i,bool high){float x=(i-8)*.13f;
          return p+r*x+Z*(high?3.57f:.61f*fabsf(x))+n*(.125f+.074f*sinf(x*11));};
       m.quad(point(j,0),point(j+1,0),point(j+1,1),point(j,1),ivory,col);
       rod(point(j,0),point(j+1,0),.036,GILT,6);
    }
    rod(p-r*1.3+Z*3.59+n*.19,p+r*1.3+Z*3.59+n*.19,.067,GILT);
    P q=p+Z*1.92+n*.212;
    m.ring(q,r*.48,Z*.48,.034,ivory,GILT,32);
    for(int j=0;j<8;j++){
      auto sp=[&](int i){return q+(r*cosf(i*tau/8)+Z*sinf(i*tau/8))*(i%2?.115:.387);};
      m.tri(q,sp(j),sp(j+1),ivory,GILT);
    }
 }
 void junction(P p,float half,int mask){
    deck(p,X*(half*2),Y*(half*2));brick(p+Z*9.03,half*2,half*2,.33,BASE);
    for(int i=0;i<4;i++){
       P n=rot(i*kPi*.5),r=cross(n,Z);
       P q=p+n*half;
       if(mask&(1<<i)){
          wall(q+n*.164,r,2*half+.68,9.35,.34,MASON);
          pane(q+Z*1.03,r,-n,1.67,5.73,true);
       }else{
          wall(q+Z*7.94,r,2*half,1.09,.26,BASE);
          for(float s:{-1.f,1.f})if(half>3.5)wall(q+r*(s*3.5),r,1.,7.99,.24,MASON);
       }
    }
    for(float s:{-1.f,1.f})arch(p+Z*5.3,normalize(X+s*Y),half*1.27,3.36,.23);
    for(float radius:{.49f,1.69f,1.84f,2.09f})m.ring(p+Z*.022,X*radius,Y*radius,.044,gold,GILT,72);
    for(int j=0;j<16;j++){
       P d=rot(j*tau/16.f),e=cross(d,Z),q=p+Z*.023;
       m.tri(q+d*(j%2?1.08:1.64),q+d*.53+e*.12,q+d*.53-e*.12,gold,GILT);
    }
    chandelier(p+Z*5.16,1.29);
 }
 void chandelier(P p,float radius){
   rod(p+Z*.1,p+Z*4.09,.028,STEEL);
   for(int j=0;j<16;j++){
      P q=p+rot(tau*j/16)*radius;
      P v=p+rot(tau*(j+1)/16)*radius;
      rod(q,v,.073,GILT,7);
      if(j%4==0)rod(p+Z*1.73,q,.037,STEEL,5);
      rod(q,q+Z*.33,.054,WAX,7);
      m.cone(q+Z*.33,q+Z*.51,.043,.002,ivory,FLAME,6);
   }
   a.beacons.push_back(make_float4(p+Z*.33,1.28f));
 }
 void atrium(){
    P hub=vec(0,-64,0);
    // Stone pintle beneath the lower landing. No pillar intersects the walking surface.
    column(hub-Z*8.02,1.29,10.43);
    for(float h:{2.28f,2.57f,2.91f})m.cone(hub+Z*h,hub+Z*(h+.32),1.53,1.82,ivory,h>2.5?GILT:BASE,40);
    stair(0);stair(1);
    deck(hub-Z*8,X*32,Y*32);
    m.ring(hub-Z*7.92,X*7,Y*7,.48,ivory,GILT,72);
    for(int j=0;j<4;j++){
      P n=rot(kPi*j*.5),r=cross(n,Z),q=hub+n*16;
      wall(q-Z*8,r,32.32,8,.59,BASE);
      for(int i=0;i<3;i++){
        P floor=hub+Z*(7.2*i);
        P start=floor+11*n;
        // The swept path of each stair end is a circle. The gallery and its
        // load-bearing lip follow this circle all the way through the quarter turn.
        const float radius=10.84f;
        for(int b=-16;b<16;b++){
           float t=b*kPi/64.f,u=(b+1)*kPi/64.f;
           P A=floor+(n*cosf(t)+r*sinf(t))*radius,B=floor+(n*cosf(u)+r*sinf(u))*radius;
           P C=floor+n*16+r*(16*tanf(t)),D=floor+n*16+r*(16*tanf(u));
           m.quad(A,B,D,C,ivory,SLATE);
           m.quad(C-Z*.94,D-Z*.94,B-Z*.94,A-Z*.94,ivory,BASE);
           m.quad(A,B,B-Z*.94,A-Z*.94,ivory,MASON);
           for(float h:{.14f,.36f,.83f})rod(A-Z*h,B-Z*h,h>.7?.17:.102,h>.7?GILT:LIME,8);
           if(b%2==0)slab(A-Z*.77,(B-A)*.53,n*.26,Z*.38,STEEL);
           if(b>=4||b< -4){
              rod(A,A+Z*1.08,.058,STEEL);
              for(float h:{.12f,.91f,1.065f})rod(A+Z*h,B+Z*h,h>1?.095:.052,h>1?OAK:GILT);
              if(b%4==0){
                rod(A,A+Z*1.17,.114,BASE);
                m.ell(A+Z*1.22,vec(.142,.142,.181),ivory,GILT,8,6);
              }
           }
        }
        for(float s:{-1.f,1.f}){
           P landing=start+r*(s*2.39)+n*.095;
           rod(landing,landing+Z*1.43,.173,LIME,9);
           lamp(landing+Z*1.83,.83);
        }
        // Fold the guard rail into the stone only after this landing is connected.
        bool dockA=(i==0&&j==1)||(i==1&&(j==3||j==2))||(i==2&&j==0);
        bool dockB=(i==0&&j==2)||(i==1&&(j==0||j==3))||(i==2&&j==1);
        auto mark=m.v.size();
        rail(start+n*.068-r*2.22,start+n*.068+r*2.22,12,true);
        if(dockA||dockB)for(size_t k=mark;k<m.v.size();k++)m.v[k].n.w=dockA?(dockB?-5.f:-3.f):-4.f;
        P threshold=q+Z*(7.2*i);
        bool door=(j==1&&(i==0||i==2))||(j==2&&i==0)||(j==0&&i==1);
        if(door){
          for(float s:{-1.f,1.f})wall(threshold+r*s*9.48+n*.18,r,13.07,7.23,.33,MASON);
          wall(threshold+n*.18+Z*5.94,r,6.,1.26,.33,MASON);
          arch(threshold-n*.11+Z*3.14,r,2.82,2.78,.22);
        }else{
          wall(threshold+n*.18,r,32.51,7.23,.33,MASON);
          if(j!=3){
            pane(threshold+Z*.87,r,-n,1.91,5.48,true);
          }
        }
        if(j!=3)for(int k:{-2,-1,1,2}){
           P loc=threshold+r*(k*6.24);
           if((i+j+abs(k))%3==0)tapestry(loc-n*.18+Z*1.24,r,-n,i+j+abs(k));
           else pane(loc+Z*.86,r,-n,1.68,5.23,true);
        }
        for(int k:{-2,-1,0,1,2}){
           P loc=threshold+r*(k*6.24)-n*.64;
           for(float side:{-1.f,1.f}){
             P post=loc+r*(side*2.94);
             column(post,.258,5.16);
             if(k==0||k==2||k==-2)torch(post+Z*2.84,-n);
           }
           arch(loc+Z*5.16,r,2.94,1.78,.23);
        }
        for(float y:{.52f,6.97f})wall(threshold+Z*y-n*.162,r,31.98,.18,.43,LIME);
      }
      if(j==3){
         // Luminous tracery on the southern end of the shaft.
         for(float x:{-12.2f,-8.23f,8.23f,12.2f})pane(q+r*x+Z*.86-n*.19,r,-n,1.59,19.84,true);
         rose(q+Z*13.72-n*.984,r,-n,5.21);
         for(int k=-1;k<=1;k++)pane(q-n*.97+Z*1.21+r*3.69*k,r,-n,1.51,6.04,true);
      }
      wall(q+Z*21.6+n*.18,r,32.42,11.4,.42,MASON);
      for(float x:{-10.f,0.f,10.f})pane(q+r*x+Z*22.31,r,-n,2.23,8.7,true);
      for(int k=-2;k<=2;k++){
         P root=hub+r*(k*5.52)+n*15.32+Z*21.28;
         rod(root,hub+Z*31.71,.267,OAK);
         rod(root+n*.15,hub+Z*31.29,.104,GILT,6);
      }
      for(int i=0;i<3;i++){
        // Gold joining line just inside each gallery edge.
        P start=hub+n*11.62+Z*(i*7.2+.018);
        rod(start-r*11.59,start+r*11.59,.032,GILT,6);
      }
    }
    brick(hub+Z*32.,32.,32.,.47,SKY);
    chandelier(hub+Z*23.1,4.27);chandelier(hub+Z*24.97,2.84);
    rod(hub+Z*25.77,hub+Z*32,.105,GILT);
    for(int j=0;j<36;j++){
       P p=hub+rot(tau*j/36)*9.+Z*(18.4+4*dice(j));
       rod(p,p+Z*.42,.058,WAX);m.cone(p+Z*.42,p+Z*.59,.04,.001,ivory,FLAME,6);
       a.candles.push_back(p+Z*.49);
    }
 }
 void shelves(P p,P r,P dir,int seed){
    slab(p+Z*3.71,r*5.74,dir*.58,Z*7.42,EBONY);
    for(int j=0;j<11;j++){
      P base=p+Z*(.32+j*.62);
      slab(base+dir*.32,r*5.78,dir*.71,Z*.092,OAK);
      rod(base+dir*.689-r*2.83,base+dir*.689+r*2.83,.023,GILT,5);
      for(int k=0;k<29;k++){
        float random=dice(k*13+j*79+seed);
        P o=base+r*((k-14)*.186)+dir*(.428+random*.081)+Z*.051;
        float h=.357+.174*dice(k*11+j*39+seed);
        P color=random<.23f?vec(.12,.181,.117):random<.45?vec(.048,.101,.149):random<.68?vec(.241,.042,.016):vec(.304,.134,.041);
        slab(o+Z*(h*.5),r*.171,dir*.29,Z*h,BOOK,color*(.64f+.42f*random));
        for(float f:{.16f,.81f})slab(o+dir*.148+Z*(h*f),r*.157,dir*.012,Z*.018,GILT);
      }
    }
    for(float x:{-2.79f,0.f,2.79f})slab(p+r*x+dir*.48+Z*3.63,r*.157,dir*.69,Z*7.26,OAK);
    slab(p+Z*7.13,r*5.81,dir*1.58,Z*.35,EBONY);
 }
 void stacks(){
   P center=vec(0,-37.5,14.4);
   deck(center,X*20,Y*21);
   brick(center-Z*.38,20.1,20.99,.75,BASE);
   brick(center+Z*12.02,20.,21.,.29,SKY);
   runner(center,Y,20.98,3.46,vec(.015,.073,.128));
   for(float s:{-1.f,1.f}){
     P p=center+X*s*10;
     wall(p,Y,21.,12.,.46,MASON);
     for(int i=-1;i<=1;i++){
       shelves(p+Y*(i*6.42)-X*(s*.37),Y,-X*s,17+9*i+s);
       pane(p+Y*(i*6.42)-X*(s*.31)+Z*7.87,Y,-X*s,1.7,3.64,true);
     }
     for(int i=0;i<4;i++){
        P p0=p+Y*((i-1.5)*6.43)-X*s*1.08;
        column(p0,.293,7.31);torch(p0-X*s*.18+Z*3,-X*s);
     }
   }
   for(int j=0;j<4;j++)arch(center+Z*7.31+Y*((j-1.5)*6.43),X,8.92,4.52,.298,OAK);
   P end=center+Y*10.5;
   wall(end+Y*.21,X,20.,12.,.43,MASON);
   rose(end-Y*.23+Z*6.87,X,-Y,3.72);
   for(float s:{-1.f,1.f}){
     pane(end+X*s*6.82+Z*.96,X,-Y,1.79,9.3,true);
     torch(end+X*s*4.57+Z*2.7,-Y);
   }
   chandelier(center+Z*6.17,2.16);
 }
 void build(){
    // The open south gate of the Great Hall, followed by three possible routes.
    for(float s:{-1.f,1.f}){
       P p=vec(2.92*s,-25.47,0);
       tapestry(vec(s*5.43,-25.15,1.05),X,Y,s>0?2:0);
       for(float x:{3.84f,7.02f})column(vec(s*x,-25.12,0),.221,5.34);
       arch(vec(s*5.43,-25.13,5.27),X,1.63,2.29,.192);
       column(p,.375,5.08);
       torch(p+Z*3.05,Y);
       wall(p+X*s*.534-Y*.57,Y,1.6,8.45,1.09,MASON);
       // Open, iron-strapped oak leaves folded back into the passage.
       P leaf=vec(s*2.85,-27.32,0);
       wall(leaf,Y,2.64,5.02,.18,OAK);
       for(float h:{.45f,2.32f,4.46f})wall(leaf-X*s*.113+Z*h,Y,2.64,.13,.065,STEEL);
    }
    arch(vec(0,-25.13,5.03),X,2.92,3.07,.32);
    aisle(vec(0,-26.05,0),-Y,4.95,4,1,0);
    junction(vec(0,-35,0),4,0);
    aisle(vec(0,-39,0),-Y,9,4,2,0);
    for(float s:{-1.f,1.f}){
       int q=s<0?1:2;
       aisle(vec(s*4,-35,0),X*s,18,3,4,q);
       junction(vec(s*25,-35,0),3,s<0?2:3);
       float h=s<0?0:7.2f;
       if(s<0)aisle(vec(-25,-38,0),-Y,23,3,5,1);
       else{
          aisle(vec(25,-38,0),-Y,1,3,1,2);
          aisle(vec(25,-39,0),-Y,21,3,5,2,true);
          aisle(vec(25,-60,7.2),-Y,1,3,1,2);
       }
       junction(vec(s*25,-64,h),3,s<0?8:9);
       aisle(vec(s*22,-64,h),X*(-s),6,3,1,q);
    }
    atrium();stacks();
 }
};
