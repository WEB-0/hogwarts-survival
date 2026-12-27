#pragma once
// Local +X follows the shaft. Curved rosewood, individual willow switches,
// brass bindings, two folding stirrups and an inlaid maker's mark.
namespace nimbus {
static P shaft(float t){
   float u=clamp((t-.36f)/.34f,0.f,1.f);
   return vec(-.42+1.62*t,.012*sin(t*6.28),.045*t+.171*u*u*(3-2*u)+.018*sin(t*2.79));
}
static void craft(Mesh&m,bool riding){
   const P varnish=vec(.58,.117,.027),wire=vec(1.33,.683,.143),band=vec(1.42,.801,.236);
   auto radius=[](float t){return .025f+.011f*(1-t)+.012f*expf(-sq((t-.962f)*22.f));};
   auto surface=[&](float t,float a,float offset){
      P tangent=normalize(shaft(t+.002)-shaft(t-.002));
      P side=normalize(cross(Z,tangent));
      P n=side*cosf(a)+cross(tangent,side)*sinf(a);
      return shaft(t)+n*(radius(t)+offset);
   };
   auto emit=[&](float t,int j){
      P p=surface(t,tau*j/32,0);
      m.vertex(p,normalize(p-shaft(t)),varnish*(.42+.071*cosf(j*1.44)),14);
   };
   for(int i=0;i<72;i++)for(int j=0;j<32;j++){
      float t=i/72.f,u=(i+1)/72.f;
      emit(t,j);emit(t,j+1);emit(u,j);
      emit(t,j+1);emit(u,j+1);emit(u,j);
   }
   P last=shaft(1);
   m.ell(last,{.019f,.032f,.032f},varnish*.4,14);
   for(float t:{.702f,.711f,.89f,.9f,.976f})for(int j=0;j<32;j++){
      float a=tau*j/32,b=tau*(j+1)/32,end=t+(t==.9f?.009:.004);
      m.quad(surface(t,a,.0009),surface(t,b,.0009),surface(end,b,.0009),surface(end,a,.0009),wire*.86,15);
   }
   for(float side:{-1.f,1.f})for(int i=0;i<36;i++){
      float t=.719+i*.0046,u=t+.0046;
      auto filigree=[&](float f){return kPi*.5+side*(.21f+.33f*sqrtf(max(0.f,sinf(kPi*(f-.719f)/.166f)))+.12f*cosf(f*112));};
      float a=filigree(t),b=filigree(u);
      m.quad(surface(t,a,.0006),surface(t,a+.041,.0006),surface(u,b+.041,.0006),surface(u,b,.0006),wire*.83,15);
   }
   if(riding)return;
   auto size=[](float t){return (.068f+.092f*sinf(t*kPi))*(1.f-.9f*powf(t,4));};
   auto bundle=[](float t){return vec(-.368-.943*t,0,-.042*t-.062*t*t);};
   for(int k=0;k<15;k++){
      float t=k/15.f,u=(k+1)/15.f;
      m.cone(bundle(t),bundle(u),size(t),size(u),{.167f,.029f,.009f},14,24,false);
   }
   for(int j=0;j<126;j++){
      float a=j*2.39996,twist=.36f*dice(j+16),l=.914f+.102f*dice(j);
      float w=.0027+.0041*dice(j+74);
      P shade=vec(.242,.047,.011)*(.19+1.02*dice(21*j+61)),prev{};
      for(int i=0;i<=12;i++){
        float t=i*l/12,theta=a+twist*t+.023f*sinf(t*7.f+j);
        P p=bundle(t)+(Y*cosf(theta)+Z*sinf(theta))*(size(t)*(.953+.086*dice(234+j))+.0025*sinf(17*t+j));
        if(i)m.cone(prev,p,w,w*(i==12?.12:1.),shade,14,4,false);
        prev=p;
      }
   }
   for(float t:{.035f,.104f,.18f,.672f}){
       float dx=t>.5?.013:.036;
       for(int j=-1;j<=1;j++){
          float l=t+dx*j*.61;
          m.cone(bundle(l-dx*.31),bundle(l+dx*.31),size(l-dx*.31)+.012,size(l+dx*.31)+.012,j==0?band:wire,15,26,false);
       }
   }
   for(float side:{-1.f,1.f}){
      P root=vec(-.436,side*.082,-.037);
      P path[]={root,root+vec(.03,side*.053,-.084),root+vec(.024,side*.073,-.221),root+vec(.053,side*.109,-.31),root+vec(.16,side*.109,-.31),root+vec(.189,side*.073,-.221),root+vec(.136,side*.044,-.109),root+vec(.071,0,.015)};
      for(int j=1;j<8;j++)m.cone(path[j-1],path[j],.009,.009,wire,15,7);
      m.cone(path[3],path[4],.013,.013,band,15,8);
      m.ell(root,vec(.027,.02,.027),band,15);
   }
}
static void scene(Art&a,const Game&g,float t){
   if(g.mode==TITLE)return;
   auto&m=a.body;
   if(g.flying){
      // With the wand in the right hand, the broom rises just to the left of the reticle.
      P dir=normalize(a.fw+a.rt*.142+a.vt*(.044+.022*sin(t*2.6)));
      P crossbar=normalize(cross(a.vt,dir));
      m.basis(a.eye-a.rt*.323-a.vt*.54+a.fw*.069,dir,crossbar,normalize(cross(dir,crossbar)));
      craft(m,true);m.basis();
      float strength=clamp((len(g.vel)+fabsf(g.vz)-11)/25.f,0.f,1.f);
      if(strength>.02)for(int j=0;j<34;j++){
         float f=fmodf(t*(1.3+.6*dice(j))+dice(j+36),1.f),angle=j*2.4f;
         P q=a.eye+(a.rt*1.14*cosf(angle)+a.vt*.74*sinf(angle))*(1+.64*dice(j))+a.fw*(3-2.36*f);
         a.arc(q,q+a.fw*(.16+.41*strength),.0024,vec(.22,.451,.66)*strength*sinf(kPi*f));
      }
      return;
   }
   for(int k=0;k<2;k++){
      V rack=rack_position(k);
      if(hypotf(g.pos.x-rack.x,g.pos.y-rack.y)>46)continue;
      P front=k?X:Y,w=k?-Y:X;
      P door=k?vec(-108.02,72,0):vec(-72,11.9,0);
      if(g.level<10||g.unlock>4.5f&&g.level==10){
         float rise=g.level<10?0:clamp((6-g.unlock)/1.5f,0.f,1.f);
         float high=5.25f*rise*rise;
         P gate=door+Z*high;
         for(int i=-8;i<=8;i++){
            P post=gate+w*(i*.418);
            m.cone(post+Z*.245,post+Z*5.37,.062,.062,iron,BRASS,8);
            m.cone(post+Z*.33,post,.118,0,gold,BRASS);
            for(float z:{.69f,3.68f})m.ell(post-front*.058+Z*z,vec(.069,.069,.069),gold,BRASS,7,5);
         }
         for(float z:{.64f,.74f,3.61f,3.77f,5.f})m.box(gate+Z*z,w*3.56,front*.061,Z*.05,brass,BRASS);
         P badge=gate-front*.13+Z*2.16;
         m.cone(badge-front*.06,badge+front*.1,.73,.73,vec(.044,.022,.013),BLACK,36);
         for(float d:{-1.f,1.f})m.ring(badge+front*d*.119,w*.643,Z*.643,.047,fire*.55,LUMEN);
         P q=badge-front*.128;
         m.box(q,w*.228,front*.04,Z*.158,gold,15);
         m.ring(q+Z*.159,w*.143,Z*.185,.043,fire*.81,LUMEN,32,kPi);
         m.ell(q-front*.055,vec(.046,.046,.068),iron,BLACK);
      }
      if(!g.owns){
         P o=point(rack,1.12+.051*sinf(2.11*t));
         P d=normalize(w+Z*.33f+front*.117f),side=normalize(cross(Z,d));
         m.basis(o,d,side,normalize(cross(d,side)));craft(m,false);m.basis();
         float bright=g.level>=10?1.f:.28f;
         P tint=g.level>=10?vec(1.49,.738,.185):vec(.48,.78,1.13);
         a.glow(o,1.74,tint*(.123*bright));
         for(int j=0;j<28;j++){
            float u=fmodf(dice(j+4)+t*.41f,1.f);
            P p=o+2.28*d*(dice(j)-.5f)+rot(t+j*4.5)*.183+Z*(u-.5);
            a.glow(p,.069,tint*(bright*sinf(u*kPi)));
         }
         P pad=point(rack,.046);
         a.fx.ring(pad,w*1.33,front*.48,.018,tint*(.56*bright),LUMEN);
      }
   }
}
}
