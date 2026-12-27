#pragma once
// Effects are attached to the locked telegraph, not the camera or the moving caster.
inline void curses(Art &art,const Game &world,const Duel &g,float t){
 if((g.windup<=0&&g.impact<=0)||g.boss<0)return;
 float timeLeft=g.windup/max(.01f,g.duration);
 float burst=g.impact/.39f;
 float fade=g.windup>0?1.f:burst;
 float beat=.7+.3*cosf(t*11);
 P c=point(g.danger,g.danger_z);
 P tint=(g.pattern==0?vec(3.74,.064,.135):g.pattern==1?vec(.116,1.46,3.4):g.pattern==2?vec(1.74,.21,3.71):vec(3.81,.838,.102))*fade;
 auto ground=[&](P p){
    p.z=c.z+.14f;if(world.flying)return p;
    if(c.x< -28.01f){
       p.z=.146f+outside_height(p.x,p.y);
       if(p.y<1&&p.x< -64&&p.x> -118)p.z-=.034;
    }
    if(c.x>22&&c.y< -38)p.z=.225f+7.2f*clamp((-p.y-39)/21.f,0.f,1.f);
    if(world.stair>=0&&fabs(c.x)<11.1f&&fabs(c.y+64)<11.1f){
       float a=kPi-(world.stair+world.swing*world.swing*(3-2*world.swing))*kPi*.5;
       p.z=.236f+stair_surface(world.stair,p.x*sinf(a)+(p.y+64)*cosf(a));
    }
    return p;
 };
 auto light=[&](P p,float u){
    float height=.17f+.14f*beat+(1-timeLeft)*.22f+burst*(1.35f+1.64f*dice(u));
    P end=p+Z*height;
    art.arc(p,end,.011+.029*burst,tint*(.5+.52*burst));
    art.glow(p,.68+burst,tint*.181);art.glow(end,.133+burst*.21,tint*.41);
 };
 auto rim=[&](float radius,float width,float power,bool rays){
    for(int i=0;i<96;i++){
       P d=rot(i*tau/96),e=rot((i+1)*tau/96);
       P a=ground(c+d*radius),b=ground(c+e*radius);
       art.arc(a,b,width,tint*power);
       if(rays&&i%3==0)light(a,i);
    }
 };
 if(g.pattern==3){
    P u=point(g.aim,0),v=cross(Z,u);
    for(int j=0;j<2;j++){
       for(int i=0;i<54;i++){
          float d=g.span*(i/27.f-1);
          P p=c+u*d,q=p+u*(g.span/27.f);
          for(float side:{-1.f,1.f}){
             P a=ground(p+v*(side*g.radius)),b=ground(q+v*(side*g.radius));
             art.arc(a,b,.078,tint);
             if(i%4==0)light(a,i);
          }
          if(i%3==0)art.arc(ground(p-v*g.radius),ground(p+v*g.radius),.026,tint*.57);
          if(burst>0)art.arc(ground(p)+Z*1.4,ground(q)+Z*1.4,.13,tint);
       }
       std::swap(u,v);
    }
 }else if(g.pattern==1){
    P axis=point(g.aim,0),normal=cross(axis,Z);
    for(int j=0;j<52;j++){
       float f=j/52.f;
       P start=c+axis*(g.span*f),end=c+axis*(g.span*((j+1)/52.f));
       for(float side:{-1.f,1.f}){
          P delta=normal*side*g.radius;
          P a=ground(start+delta),b=ground(end+delta);
          art.arc(a,b,.049,tint);
          if(j%3==0)light(a,j);
          if(j%6==0)art.arc(a,ground(start+axis*.71),.027,tint*.65);
       }
       if(burst>0){
          P q=ground(start)+Z*.98,r=ground(end)+Z*.98;
          art.arc(q,r,.072*burst,tint*1.92);
          art.glow(q,1.53,tint*.213);
       }
    }
    for(float d:{0.f,g.span})art.arc(ground(c+axis*d+normal*g.radius),ground(c+axis*d-normal*g.radius),.059,tint);
 }else if(g.pattern==2){
    rim(g.span,.072,1.25,true);rim(g.radius,.067,1,true);
    rim(g.span+(g.radius-g.span)*timeLeft,.052,.76,false);
    for(int i=0;i<36;i++){
       P d=rot(i*tau/36);
       P a=ground(c+d*(g.span+.28)),b=ground(c+d*(g.radius-.28));
       art.arc(a,b,.018,tint*.48);
       if(burst>0)light(lerp(a,b,dice(i)),i);
    }
 }else{
    rim(g.radius,.05,1.,true);
    rim(g.radius*timeLeft,.033,.88,false);
 }
 P caster=point(world.enemy[g.boss].p,world.enemy[g.boss].z);
 P anchor=g.pattern==1?ground(c+point(g.aim,0)*g.span):ground(c);
 for(int i=0;i<31;i++){
    float u=i/31.f;
    P q=lerp(anchor,caster,u)+Z*(sinf(u*kPi)*(1.38+timeLeft*.66));
    art.glow(q,.165f+burst*.49f,tint*.46);
 }
}
