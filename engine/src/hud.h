#pragma once
#import <Cocoa/Cocoa.h>
#include "world.h"
#include "lore.h"
#define fmt(s,...) [NSString stringWithFormat:@s, __VA_ARGS__]
namespace overlay {
using C=unsigned;
static const C amber=0xedc487,white=0xfff3db,ink=0x06111f,snow=0xd9eaf4,mint=0x70f8d5,ice=0x9ae1fe;
static NSColor* color(C hex,float a=1){
 return [NSColor colorWithSRGBRed:((hex>>16)&255)/255.f green:((hex>>8)&255)/255.f blue:(hex&255)/255.f alpha:a];
}
static NSString* timer(int n){return fmt("%02d:%02d",n/60,n%60);}
struct Hud{
 vector<unsigned char> pixels;
 CGContextRef cg;
 int best=0;
 float H=810,x=-1,y=-1;
 bool muted=false,atlas=false,musicOn=true;float audioUntil=0;
 float mid(){return H/2;}
 bool inside(float l,float t,float w,float h){return x>=l&&x<=l+w&&y>=t&&y<=t+h;}
 void rect(float l,float t,float w,float h,C col,float opacity=1){
   CGContextSetFillColorWithColor(cg,color(col,opacity).CGColor);CGContextFillRect(cg,CGRectMake(l,t,w,h));
 }
 void border(float l,float t,float w,float h,C col,float a=1,float width=1){
   CGContextSetStrokeColorWithColor(cg,color(col,a).CGColor);CGContextSetLineWidth(cg,width);
   CGContextStrokeRect(cg,CGRectMake(l,t,w,h));
 }
 void fade(float x,float y,float a,float b,C c,float start,float end){
   NSArray* values=@[(__bridge id)color(c,start).CGColor,(__bridge id)color(c,end).CGColor];
   CGGradientRef grad=CGGradientCreateWithColors(nil,(__bridge CFArrayRef)values,nil);
   CGContextDrawLinearGradient(cg,grad,CGPointMake(x,y),CGPointMake(a,b),0);CGGradientRelease(grad);
 }
 void text(NSString* str,float x,float y,float size,C col=white,float align=0,int type=0,float track=0,float alpha=1){
   NSFont* f=type==1?[NSFont fontWithName:@"AppleMyungjo" size:size]:type==2?[NSFont fontWithName:@"Baskerville" size:size]:type==3?[NSFont monospacedDigitSystemFontOfSize:size weight:NSFontWeightSemibold]:[NSFont systemFontOfSize:size weight:type==4?NSFontWeightBold:NSFontWeightMedium];
   if(!f)f=[NSFont systemFontOfSize:size];
   NSDictionary* data=@{NSFontAttributeName:f,NSForegroundColorAttributeName:color(col,alpha),NSKernAttributeName:@(track)};
   auto z=[str sizeWithAttributes:data];
   [str drawAtPoint:NSMakePoint(round(x-z.width*align),round(y-z.height*.5)) withAttributes:data];
 }
 void line(float a,float b,float x,float y,C c,float w=1,float opacity=1){
   CGContextSetLineWidth(cg,w);CGContextSetStrokeColorWithColor(cg,color(c,opacity).CGColor);
   CGContextBeginPath(cg);CGContextMoveToPoint(cg,a,b);CGContextAddLineToPoint(cg,x,y);CGContextStrokePath(cg);
 }
 void dot(float x,float y,float r,C col,float a=1){
   CGContextSetFillColorWithColor(cg,color(col,a).CGColor);
   CGContextFillEllipseInRect(cg,CGRectMake(x-r,y-r,2*r,2*r));
 }
 void ring(float x,float y,float r,C col,float a=1,float w=1,float amount=1){
   CGContextSetLineWidth(cg,w);CGContextSetStrokeColorWithColor(cg,color(col,a).CGColor);
   CGContextBeginPath(cg);CGContextAddArc(cg,x,y,r,-kPi*.5,kPi*(2*amount-.5),0);CGContextStrokePath(cg);
 }
 void panel(float x,float y,float w,float h,C c=amber,float a=.88f){
    rect(x,y,w,h,ink,a);border(x,y,w,h,c,.42f);
    for(int i:{-1,1})for(int j:{-1,1}){
       float u=i>0?x+w:x,v=j>0?y+h:y;
       line(u-i*9,v,u,v,c,1.3,.81);line(u,v,u,v-j*6,c,1.3,.81);
    }
 }
 // Curved handle, brass binding and a tapered sheaf, also used on the compass.
 void broom(float x,float y,float scale,C col){
    CGContextSaveGState(cg);CGContextTranslateCTM(cg,x,y);
    CGContextScaleCTM(cg,scale,scale);CGContextRotateCTM(cg,-.62);
    CGContextSetLineCap(cg,kCGLineCapRound);
    CGContextSetStrokeColorWithColor(cg,color(col).CGColor);
    CGContextSetLineWidth(cg,1.9);CGContextBeginPath(cg);CGContextMoveToPoint(cg,-4,0);
    CGContextAddCurveToPoint(cg,8,0,6,-2.6,14,-2.6);CGContextStrokePath(cg);
    for(int i=-2;i<=2;i++){
       CGContextSetLineWidth(cg,1.25);CGContextBeginPath(cg);
       CGContextMoveToPoint(cg,-4,i*.59);CGContextAddQuadCurveToPoint(cg,-10,i*2.6,-15+abs(i),i*.83);
       CGContextStrokePath(cg);
    }
    line(-3.9,-1.82,-3.9,1.82,ink,1.54);line(-3.,-1.91,-3.,1.91,col,1.07);
    CGContextRestoreGState(cg);
 }
 void pin(float x,float y,bool selected,bool small,float time){
    C c=selected?0xffcd67:0xc0d4de;
    float r=small?9:16;
    if(selected){
        float f=fmodf(time*.77f,1.f);ring(x,y,r+2+7*f,c,.8f*(1-f),1.55);
    }
    dot(x,y,r+1,ink);ring(x,y,r,c,1,selected?2:1.15);broom(x,y,r/17.f,c);
 }
 void button(float l,float t,float w,float h,NSString* title,NSString* hint){
   bool over=inside(l,t,w,h);
   rect(l,t,w,h,ink,.87);border(l,t,w,h,amber,.96,1.2);
   rect(l+4,t+4,w-8,h-8,over?0xffe0a3:0xe8bc7a);

   text(title,l+w*.446,t+h*.51,21,ink,.5,4,.6);text(hint,l+w*.78,t+h*.51,15,0x62401c,.5,4,.6);
 }
 void key(float x,float y,float w,NSString* key,NSString* label){
    rect(x,y-13,w,26,0x040d19,.67);border(x,y-13,w,26,amber,.51);
    text(key,x+w/2,y+1,13,white,.5,4,.43);text(label,x+w+10,y+1,16,snow);
 }
 int hit(int mode){
   if(mode==PICK){for(int i=0;i<3;i++)if(inside(377+337*i,H-120,326,101))return i;}
   else if(mode==TITLE){if(inside(99,mid()+3,462,63))return 0;}
   else if(mode!=LIVE){
     if(inside(562,mid()+36,316,62))return 0;
     if(inside(562,mid()+108,316,46))return 1;
     if(mode==PAUSE&&inside(562,mid()+156,316,45))return 2;
   }
   return -1;
 }
 void home(){
   fade(0,0,890,0,0x020911,.99,0);
   fade(0,0,610,0,0x07101c,.72,0);
   fade(0,H,0,H-198,0x01060a,.92,0);
   float c=mid();
   line(101,c-177,144,c-177,amber,1.3,.9);
   text(@"HOGWARTS SURVIVAL",163,c-177,17,amber,0,2,4.8);
   text(lore::title,94,c-109,58,white,0,1,-1.5);
   text(@"방어술 10레벨부터 황금빛 길을 따라 빗자루를 찾으세요.",101,c-41,17,snow);
   const float l=99,t=c+3;
   panel(l,t,462,63,amber,.81);
   rect(l+3,t+3,456,57,hit(TITLE)==0?0xffdfa4:0xf0cf96);
   CGContextSaveGState(cg);CGContextClipToRect(cg,CGRectMake(l+3,t+3,456,57));
   fade(l+3,t+3,l+3,t+60,0x995019,.01,.25);CGContextRestoreGState(cg);
   text(@"호그와트 탐험 시작",l+23,t+31,21,ink,0,4,.45);
   border(l+377,t+18,63,27,0x583d23,.67);
   text(@"ENTER",l+409,t+32,13,ink,.5,4,.6);
   if(best)text(fmt("탐험 최고 기록    %d마리 격퇴",best),101,c+98,16,amber);
   line(100,H-137,583,H-137,amber,1,.41);
   key(101,H-101,70,@"WASD",@"이동");key(254,H-101,60,@"마우스",@"시점");key(413,H-101,37,@"E",@"패트로누스");
   key(101,H-58,70,@"SPACE",@"회피");key(254,H-58,60,@"TAB",@"지도");key(413,H-58,37,@"F",@"전체 화면");
   text(muted?@"M   전체 소리 꺼짐":@"M   전체 소리 켜짐",1372,H-93,15,snow,1);
   text(musicOn?@"N   배경음악 켜짐":@"N   배경음악 꺼짐",1372,H-58,15,amber,1);
 }
 static NSString* place(const Game&g){

   if(g.zone==8&&fabsf(g.pos.x+91)<3.35)return @"돌다리";
   if(g.zone==4)return g.pos.x<0?lore::west:lore::east;
   return lore::locations[clamp(g.zone,0,16)];
 }
 void layout(const Game&g,int layer,float z,bool small){
    auto room=[&](float x,float y,float w,float h,C tone=0x23465a){
      rect((x-w*.5f)*z,(-y-h*.5f)*z,w*z,h*z,tone,small?.57:.88);
      border((x-w*.5f)*z,(-y-h*.5f)*z,w*z,h*z,0xb7ced7,.67,1.1);
    };
    if(g.flying){
      rect(-28*z,-78*z,201*z,292*z,0x364658,.91);
      border(-28*z,-78*z,201*z,292*z,amber,.56);
      for(V t:{V{13,-25},V{60,-100},V{34,-128},V{88,-33},V{-5,-170}}){
         dot(t.x*z,-t.y*z,11*z,ink,.91);ring(t.x*z,-t.y*z,11*z,amber,.75);
      }
    }
    if(layer==0){
      room(-128,37,7,73,0x665438);
      room(-114,72,28,7,0x665438);
      for(int i=2;i<50;i+=4)line(-131*z,-i*z,-125*z,-i*z,amber,.95,.72);
      for(float width:{8.f,7.f}){
         C tone=width>7?0xb7ced7:0x715733;
         line(-46*z,16*z,-72*z,-12*z,tone,width*z);
         line(-72*z,-11*z,-72*z,-22*z,tone,width*z);
      }
      CGRect field=CGRectMake(-102*z,-126*z,60*z,108*z);
      CGContextSetFillColorWithColor(cg,color(0x225543,small?.62:.94).CGColor);
      CGContextFillEllipseInRect(cg,field);
      CGContextSetStrokeColorWithColor(cg,color(amber,.94).CGColor);
      CGContextSetLineWidth(cg,1.4);
      CGContextStrokeEllipseInRect(cg,field);
      CGContextStrokeEllipseInRect(cg,CGRectInset(field,4*z,5*z));
      line(-98*z,-72*z,-46*z,-72*z,white,1,.48);
      ring(-72*z,-72*z,9*z,white,.67);
      for(float yy:{31.f,113.f})for(float xx:{-78.f,-72.f,-66.f})dot(xx*z,-yy*z,1.26*z,amber);
      room(-152,-46.5,30,96,0x112c48);
      room(-128.5,-46.5,21,96,0x265449);
      room(-46,-45,36,58,0x345244);
      for(float y:{-35.f,-64.f}){
        room(-91,y,54,6.8,0x665438);
        room(-28,y,5,4.9,0x8d6a38);
        room(y< -50?-146.5:-152,y,y< -50?15:26,5.8,0x785333);
        for(float x:{-64.f,-118.f})dot(x*z,-y*z,2.5,amber);
        for(float x=-67;x> -117;x-=4)if(fabsf(x+91)>3.4f)line(x*z,(-y-3)*z,x*z,(-y+3)*z,amber,.95,.72);
      }
      room(-91,-49.5,6,22,0x526779);
      room(-160,-35,9,11,0x785333);
      for(float x:{-37.f,-55.f})for(float y:{-24.f,-48.f})dot(x*z,-y*z,2.4*z,0x0c271e,.87);
      room(0,-2.4,13.4,46.4);room(0,-36.75,7.32,22.5);
      for(float d:{-1.f,1.f}){
        for(int i=-1;i<=1;i++)dot(d*4.12*z,i*10.5*z,z*.76,amber,.78);
        room(15.83*d,-35,24.34,5.52,0x234641);
      }
      room(-25,-49.5,5.55,29.);
      room(-20.5,-64,9,5.55);
    }
    if(layer<2){
       room(25,-49.5,5.55,29.,0x38446a);
       room(20.5,-64,9,5.55,0x38446a);
       for(int i=0;i<11;i++)line(22.9*z,(40+i*1.86)*z,27.1*z,(40+i*1.86)*z,ice,1,.71);

    }
    if(layer==2)room(0,-37.49,18.,21.,0x284266);
    room(0,-64,32,32);
    dot(0,64*z,10.9*z,ink,.98);ring(0,64*z,10.9*z,amber,.76);
    for(int i=0;i<2;i++)if(layer==i||layer==i+1||g.stair==i){
       float a=kPi-(i+g.swing*g.swing*(3.f-2.f*g.swing))*kPi*.5;
       float dx=sinf(a)*11*z,dy=-cosf(a)*11*z;
       C tint=layer==i?amber:ice;
       line(-dx,64*z-dy,dx,64*z+dy,tint,z*3.8,.68);
       for(int k=-6;k<=6;k++){
         float x=dx*k/7,y=64*z+dy*k/7;
         line(x-.17*dy,y+.17*dx,x+.17*dy,y-.17*dx,ink,.9,.83);
       }
       dot(dx,64*z+dy,z*1.46,white);
    }
    const auto &route=directions(g);
    if(route.goal>=0){
       int end=route.wait<0?route.count-1:route.wait;
       for(int j=1;j<=end;j++){
          const Mark &u=route.path[j-1],&v=route.path[j];
          int k=v.via;
          if(k==layer || (k==5&&layer<=1) || (k>=3&&k<=4&&(k==3+layer||k==2+layer))){
             line(u.p.x*z,-u.p.y*z,v.p.x*z,-v.p.y*z,ink,4.6,.84);
             line(u.p.x*z,-u.p.y*z,v.p.x*z,-v.p.y*z,0xffc668,2.45,.96);
          }
       }
    }
    for(auto &h:g.duel)if(h.boss>=0 && h.windup>0 && (small || layer==g.layer)){
       float dx=h.danger.x*z,dy=-h.danger.y*z,r=h.radius*z;
       if(h.pattern==3){
          CGContextSaveGState(cg);
          CGContextTranslateCTM(cg,dx,dy);CGContextRotateCTM(cg,atan2f(-h.aim.y,h.aim.x));
          for(int i=0;i<2;i++){
             rect(-h.span*z,-r,2*h.span*z,2*r,0xff8123,.62);
             border(-h.span*z,-r,2*h.span*z,2*r,0xffcd87);
             CGContextRotateCTM(cg,kPi*.5);
          }
          CGContextRestoreGState(cg);
       }else if(h.pattern==1){
          CGContextSaveGState(cg);
          CGContextTranslateCTM(cg,dx,dy);
          CGContextRotateCTM(cg,atan2f(-h.aim.y,h.aim.x));
          rect(0,-r,h.span*z,2*r,0x46d8ff,.38);
          border(0,-r,h.span*z,2*r,0x93efff,.95,1.2);
          CGContextRestoreGState(cg);
       }else if(h.pattern==2){
          float safe=h.span*z;
          ring(dx,dy,(r+safe)*.5f,0xc472ff,.49,r-safe);
          ring(dx,dy,r,0xedbcff,.98,1.24);
          ring(dx,dy,safe,0xedbcff,.98,1.24);
       }else{
          dot(dx,dy,r,0xe54052,.48);
          ring(dx,dy,r,0xff9390,.98,1.4);
       }
    }
    for(auto&b:g.drops)if(b.worth>0&&(g.flying|| (b.p.x< -28?layer==0:fabsf(b.z-layer*7.2f)<3.9)))dot(z*b.p.x,-z*b.p.y,1.65,mint);
    for(auto&e:g.enemy)if(e.hp>0&&(g.flying|| (e.p.x< -28?layer==0:fabsf(e.floor-layer*7.2f)<4.1)))dot(z*e.p.x,-z*e.p.y,e.kind>=3?4.8:2.66,e.kind>=3?amber:0xff7764);
    if(layer==0&&!g.owns)for(int n=0;n<2;n++){
        V p=rack_position(n);float x=p.x*z,y=-p.y*z;
        if(g.level>=10)pin(x,y,route.goal==n,small,g.time);
        else {dot(x,y,8,ink);rect(x-4,y-1,8,6,0xffae90);ring(x,y-2,2.8,0xffae90,1,1.6);}
    }
 }
 void plan(const Game&g){
   if(g.flying){
      float x=232,y=mid()-42,z=.571;
      rect(x-198,y-174,396,398,ink,.86);border(x-198,y-174,396,398,amber,.66);
      text(@"비행 지도    ·    북쪽 ↑",x,y-152,18,amber,.5,4);
      CGContextSaveGState(cg);CGContextTranslateCTM(cg,x,y);
      layout(g,0,z,false);
      float dx=g.pos.x*z,dy=-g.pos.y*z;
      dot(dx,dy,6,ice);ring(dx,dy,8,ice);
      line(dx,dy,dx+19*sinf(g.yaw),dy-19*cosf(g.yaw),ice,3);
      CGContextRestoreGState(cg);
      text(@"퀴디치 경기장",x-42,y-92,15,white,.5,4);
      text(@"호그와트",x+50,y+44,15,white,.5,4);
      text(@"검은 호수",x-127,y+55,15,ice,.5,4);
      text(@"TAB   닫기    ·    전투 진행 중",x,y+201,15,amber,.5);
      return;
   }
   const auto &path=directions(g);
   const float top=141,ph=H-top-166,z=(ph-133)/210;
   panel(30,top,632,ph,amber,.948);
   text(lore::mapName,52,top+32,24,white,0,1);
   text(@"북쪽 ↑       TAB   닫기",640,top+31,15,amber,1,4);
   line(49,top+57,642,top+57,amber,1,.33);
   auto layer=[&](float x,float y,float scale,int i){
      CGContextSaveGState(cg);CGContextTranslateCTM(cg,x,y);
      layout(g,i,scale,false);
      if(g.stair<0?g.layer==i:g.stair==i||g.stair+1==i){
         float px=scale*g.pos.x,py=-scale*g.pos.y;
         dot(px,py,7,ink);ring(px,py,7,ice,1,1.6);dot(px,py,4.2,ice);
         line(px,py,px+14*sinf(g.yaw),py-14*cosf(g.yaw),ice,3.3);
      }
      CGContextRestoreGState(cg);
   };
   float x=264+65*z,y=top+69+126*z;
   layer(x,y,z,0);
   text(@"1층 · 성 안팎",52,top+83,15,snow,0,4);
   text(@"퀴디치 경기장",x-34*z,y-95*z,16,white,0,4);
   text(g.level<10?@"Lv. 10에 개방":g.owns?@"빗자루 보유 중":@"님부스 2000",x-34*z,y-82*z,15,g.level<10?0xffae90:amber);
   text(@"호숫가 입구",x-132*z,y-74*z,14,path.goal==1?amber:snow,1);
   text(@"안뜰 입구",x-55*z,y-17*z,14,path.goal==0?amber:snow);
   text(@"대연회장",x+10*z,y-4*z,14,snow);
   text(@"서쪽 안뜰",x-35*z,y+6*z,13,snow,.5);
   text(@"검은 호수",x-119*z,y+74*z,13,ice,1);
   text(@"선착장",x-159*z,y+21*z,13,snow,.5);
   text(@"호수 계단",x-91*z,y+24*z,13,amber,.5);
   text(@"대계단",x-20*z,y+74*z,13,snow,1);
   float h=(ph-123)*.5f;
   for(int i=1;i<3;i++){
      float ty=top+68+(i-1)*(h+6);
      bool here=g.stair<0?g.layer==i:g.stair==i||g.stair+1==i;
      rect(465,ty,181,h,here?0x163440:0x0e202d);
      if(here)border(465,ty,181,h,amber,.8);
      text(i==1?@"2층 · 동쪽 계단":@"3층 · 금서 구역",555,ty+20,15,here?amber:snow,.5,4);
      float scale=(h-49)/55;
      layer(i==1?542:555,ty+36-26*scale,scale,i);
   }
   line(49,top+ph-48,640,top+ph-48,amber,1,.33);
   dot(58,top+ph-24,4.3,ice);text(@"내 위치",71,top+ph-24,14,snow);
   dot(150,top+ph-24,4.3,0xff7764);text(@"디멘터",162,top+ph-24,14,snow);
   if(path.goal>=0){
      broom(256,top+ph-24,.83,amber);
      text(fmt("추천 경로    %@ 입구  ·  %.0f m",path.goal?@"호숫가":@"안뜰",path.metres),277,top+ph-24,15,amber,0,4);
   }else text(g.owns?@"R   탁 트인 곳에서 님부스 2000 소환":@"Lv. 10부터 빗자루까지 황금빛 길이 나타납니다",632,top+ph-24,15,amber,1);
 }
 void map(Game const& g){
   float cx=94,cy=H-101;
   dot(cx,cy,65,ink,.78);ring(cx,cy,65,amber,.86,1.2);ring(cx,cy,60,snow,.38);
   CGContextSaveGState(cg);
   CGContextBeginPath(cg);CGContextAddEllipseInRect(cg,CGRectMake(cx-59,cy-59,118,118));CGContextClip(cg);
   CGContextTranslateCTM(cg,cx,cy);CGContextRotateCTM(cg,-g.yaw);
   float z=g.flying?1.31f:2.91f;CGContextTranslateCTM(cg,-g.pos.x*z,g.pos.y*z);
   layout(g,g.flying?0:clamp(int(roundf(g.ground/7.2f)),0,2),z,true);
   if(g.nova>0&&g.stag.reach*z>7){
     // A silver bead marks the actual guardian even when it is behind you.
     float x=g.stag.p.x*z,y=-g.stag.p.y*z;
     dot(x,y,5.8,ink,.89);ring(x,y,4.5,ice,.96,1.2);
     dot(x,y,2.6,white);
     line(x,y,x+g.stag.dir.x*7,y-g.stag.dir.y*7,ice,1.5);
   }
   CGContextRestoreGState(cg);
   dot(cx,cy,6,ink,.81);
   line(cx,cy-6,cx-4,cy+4,ice,2.4);line(cx,cy-6,cx+4,cy+4,ice,2.4);
   const Guide& guide=directions(g);
   if(guide.goal>=0&&guide.count>1&&broom_status(&g)!=1){
      V p=guide.path[1].p;
      float a=atan2f(p.x-g.pos.x,p.y-g.pos.y)-g.yaw;
      float u=sinf(a),v=-cosf(a);
      for(float i:{-1.f,1.f})line(cx+u*70,cy+v*70,cx+u*59-i*v*6,cy+v*59+i*u*6,0xffce69,3);
   }else line(cx,cy-68,cx,cy-60,amber,2);
   text(@"TAB   비밀 지도",cx,H-20,14,snow,.5,4);
 }
 void live(Game const&g){
   fade(0,0,0,171,0x020711,.9,0);fade(0,H,0,H-154,0x020711,.77,0);
   // Keep progress, health and the exact fragment count in one compact group.
   float xp=clamp(float(g.xp)/g.need,0.f,1.f);
   bool low=g.hp<g.maxhp*.3;
   dot(68,63,39,ink,.93);
   ring(68,63,38,amber,.67,1.25);ring(68,63,33,ice,.26,1.2);
   ring(68,63,33,ice,1,3,xp);
   text(@"Lv.",68,49,14,amber,.5,2,1.2);
   text(fmt("%d",g.level),68,72,25,white,.5,3);
   auto bar=[&](float x,float y,float w,float h,float fraction,C col){
     rect(x-2,y-2,w+4,h+4,ink,.84);border(x-2,y-2,w+4,h+4,amber,.54);
     rect(x,y,w*clamp(fraction,0.f,1.f),h,col);
     rect(x,y,w*clamp(fraction,0.f,1.f),1,white,.48);
   };
   text(@"정신력",119,39,16,white,0,4);
   text(fmt("%.0f  /  %.0f",g.hp,g.maxhp),324,39,16,low?0xff9b8d:white,1,3);
   bar(120,57,204,9,g.hp/g.maxhp,low?0xfa6256:0x54dcb3);
   for(int k=1;k<4;k++)line(120+51*k,57,120+51*k,66,ink,1,.5);
   text(@"기억 조각",119,86,14,snow);text(fmt("%d / %d",g.xp,g.need),324,86,14,ice,1,3);
   if(low){float a=.4+.24*sinf(g.time*5);ring(68,63,42,0xff6249,a,2);}
   text(place(g),720,44,24,white,.5,4);
   if(g.nova>0){
      float f=g.nova/ward_duration(g.skills[6]);
      CGContextSaveGState(cg);CGContextClipToRect(cg,CGRectMake(106,102,242,44));
      fade(106,124,348,124,ink,.62,.08);CGContextRestoreGState(cg);
      text(@"은빛 사슴 수호 중",119,119,15,ice,0,4);
      text(fmt("%.1f초",ceilf(g.nova*10.f)*.1f),324,119,15,white,1,3);
      bar(120,134,204,4,f,ice);
   }
   NSString* region=g.stair>=0?fmt("%d층 ↔ %d층",g.stair+1,g.stair+2):fmt("%d층",g.layer+1);
   if(g.zone>=7)region=g.flying?@"비행":@"야외";
   text(fmt("%@   ·   디멘터 습격 %d차   ·   %@",region,g.wave,timer(int(g.time))),720,81,16,amber,.5,4,1.3);
   float gap=112;
   for(float d:{-1.f,1.f}){line(720+(gap+7)*d,43,720+(gap+49)*d,43,amber,1,.64);}
   text(fmt("디멘터 %d마리 격퇴",g.kills),1394,47,21,white,1,4);
   bool pair=g.duel[0].boss>=0&&g.duel[1].boss>=0;
   bool active=false;
   for(int n=0;n<2;n++){
     const Duel &h=g.duel[n];if(h.boss<0)continue;
     active=true;
     const auto &e=g.enemy[h.boss];
     float x=atlas?1207:720+(pair?(n?182:-182):0);
     CGContextSaveGState(cg);
     if(atlas)CGContextTranslateCTM(cg,0,85+n*105);
     panel(x-169,101,338,46,h.phase==3?amber:n?0xcb93e4:0xe59686,.78);
     text(fmt("%@   ·   %@",h.phase==3?@"상급 디멘터":@"정예 디멘터",lore::elites[h.phase]),x,113,17,h.phase==3?amber:white,.5,4);
     bar(x-155,132,310,5,e.hp/e.limit,h.phase==3?0xffaa35:n?0xce87ff:0xe56a58);
     if(h.windup>0){
        bool danger=exposed(&g,n);
        int id=clamp(h.pattern,0,3);
        NSString* hint=danger?lore::evade[id]:(id==2&&hypotf(g.pos.x-h.danger.x,g.pos.y-h.danger.y)<h.span?@"중앙에서 대기":@"안전 지대");
        rect(x-169,149,338,40,danger?0x551325:0x0a292b,.94);
        rect(x-169,186,338*clamp(h.windup/max(.01f,h.duration),0.f,1.f),3,danger?0xff785b:mint);
        text(fmt("%@   ·   %@   %.1f초",lore::attacks[id],hint,h.windup),x,168,15,danger?0xffbfb6:mint,.5,4);
     }
     CGContextRestoreGState(cg);
   }
   if(!atlas&&!active&&g.next_boss-g.time<6&&g.next_boss>g.time){
      text(fmt("정예 디멘터 접근 중    %d초",int(ceilf(g.next_boss-g.time))),720,115,16,white,.5,4);
   }
   if(!atlas && g.unlock>0 && (!g.owns||g.level>=20)){
      rect(482,201,476,38,ink,.86);
      text(g.level>=20?@"아즈카반의 군주가 나타났습니다":@"퀴디치 경기장 개방    ·    황금빛 길을 따라가세요",720,220,17,amber,.5,4);
   }
   if(g.flying){
       rect(1141,69,255,92,ink,.77);border(1141,69,255,92,amber,.54);
       text(@"님부스 2000",1157,90,17,amber,0,4);
       text(fmt("%.0f km/h",3.6*hypotf(len(g.vel),g.vz)),1380,90,16,white,1,3);
       text(fmt("지면 위  %.1f m",g.ground-roof_height(g.pos.x,g.pos.y)),1157,117,17,ice,0,4);
       text(@"SPACE 상승    C 하강    Q 회피    R 착륙",1157,143,13,snow);
   }else if(g.level<10)text(@"퀴디치 경기장   ·   Lv. 10에 개방",1394,79,16,amber,1,4);
   else if(!g.owns){
      const Guide& path=directions(g);
      if(path.goal>=0){
        panel(1133,70,262,63,amber,.82);
        broom(1160,101,1.08,amber);
        text(@"님부스 2000",1187,89,17,white,0,4);
        text(fmt("%.0f m",path.metres),1380,89,17,amber,1,3);
        text(broom_status(&g)==1?@"R   탑승":path.wait>=0&&path.wait<=1?@"계단이 멈추면 이동하세요":path.goal?@"호숫가 입구   ·   TAB 지도":@"안뜰 입구   ·   TAB 지도",1187,115,14,amber);
      }
   }
   if(g.chill>0){
      rect(39,105,218,32,ink,.8);
      text(fmt("서리    이동 속도 −32%%    %.1f초",g.chill),49,121,15,ice,0,4);
   }
   int ride=broom_status(&g);
   float gapY=g.pending>0?101:0;
   CGContextSaveGState(cg);
   CGContextTranslateCTM(cg,0,-gapY);
   if(!atlas){
   if(ride>0||((g.zone==11||g.zone==13)&&g.level<10)){
      NSString* info=nil;
      if(ride==1)info=@"R    님부스 2000 타기";
      if(ride==2)info=@"R    님부스 2000 부르기";
      if(ride==3)info=@"R    착륙";
      if(ride==4)info=@"C    더 내려가면 착륙할 수 있습니다";
      if(ride==5&&g.takeoff<=0&&g.ground-roof_height(g.pos.x,g.pos.y)<6)info=@"착륙 지점    ·    경기장 잔디밭, 서쪽 안뜰, 검은 호숫가";
      if(!ride)info=g.level<10?@"방어술 10레벨에 경기장과 빗자루가 열립니다":@"입구에 떠 있는 빗자루에 다가가세요";
      if(g.flying&&g.blocked>0)info=@"진로가 막혔습니다    ·    상승하거나 방향을 바꾸세요";
      if(info){
        rect(492,H-82,456,43,ink,.85);border(492,H-82,456,43,amber,.65);
        text(info,720,H-60,17,amber,.5,4);
      }
   }else if(g.level<10&&g.zone==7&&g.pos.y> -40){
      rect(483,H-82,474,43,ink,.76);
      text(@"네 기숙사 깃발이 걸린 아치 너머에 퀴디치 경기장이 있습니다",720,H-60,16,white,.5,4);
   }else if(g.level<10&&g.zone==1&&fabsf(g.pos.y+35)<4.01f){
      rect(483,H-82,474,43,ink,.76);
      text(@"슬리데린 회랑   안뜰과 경기장    ·    래번클로 회랑   동쪽 계단",720,H-60,16,white,.5,4);
   }else if(g.zone==2 || g.zone==3){
      bool turning=g.swing>0&&g.swing<1;
      NSString* msg=turning?@"계단 회전 중    ·    끝에 도착하면 잠시 기다리세요":fmt("Q   계단 회전       ·       자동 회전까지 %d초",int(ceilf(g.hold)));
      rect(478,H-82,484,44,ink,.82);
      text(msg,720,H-60,17,turning?ice:white,.5,4);
   }else if(g.time<4.8f&&g.zone<2){
     float alpha=clamp((4.8f-g.time)*1.3f,0.f,1.f);
     rect(484,H-82,472,43,ink,.73f*alpha);
     text(@"정문 오른쪽 초록 융단은 슬리데린 회랑으로 이어집니다",720,H-60,17,white,.5,0,0,alpha);
   }
   }
   if(g.nova>0 && g.stag.burst_age<.81f && !atlas){
      float opacity=clamp((.81f-g.stag.burst_age)*4.2f,0.f,1.f);
      CGContextSaveGState(cg);
      CGContextClipToRect(cg,CGRectMake(468,H-153,504,49));
      fade(468,H-124,720,H-124,0x061326,0,.79*opacity);
      fade(720,H-124,972,H-124,0x061326,.79*opacity,0);
      CGContextRestoreGState(cg);
      text([lore::patronus stringByAppendingString:@"!"],720,H-128,26,ice,.5,1,1.7,opacity);
   }
   CGContextRestoreGState(cg);
   if(!atlas)map(g);
   auto action=[&](float x,NSString* key,NSString* name,float wait,float full){
     float y=H-78;
     dot(x,y,33,ink,.81);ring(x,y,32,amber,.58);
     ring(x,y,28,wait>0?amber:ice,.95,2.2,1.f-wait/full);
     if(wait>0)text(fmt("%.1f",wait),x,y,16,amber,.5,3);
     else text(key,x,y,13,white,.5,4);
     text(name,x,y+49,15,white,.5,4);
   };
   action(224,g.flying?@"Q":@"SPACE",@"회피",g.dash,2.26f-.23f*g.skills[4]);action(314,@"E",@"패트로누스",g.shock,9.f-1.4f*g.skills[6]);
   if(audioUntil>g.time){
      panel(1125,420,276,37,ice,.88);
      text(muted?@"전체 소리 꺼짐    M":musicOn?@"배경음악 켜짐    N":@"배경음악 꺼짐    N",1263,438,16,white,.5,4);
   }
   // Indicate the closest threat outside the player's forward view.
   float nearest=g.flying?10.f:5.8f,angle=0;bool danger=false;
   for(const auto&e:g.enemy)if(e.hp>0 && fabsf(e.floor-g.ground)<3.){
      float u=e.p.x-g.pos.x,v=e.p.y-g.pos.y,d=hypotf(u,v);
      float a=atan2f(u,v)-g.yaw;
      if(d<nearest&&cosf(a)<.59){angle=a;nearest=d;danger=true;}
   }
   if(danger||g.drain>0){
       bool hit=g.drain>0;
       float a=hit?atan2f(g.source.x-g.pos.x,g.source.y-g.pos.y)-g.yaw:angle;
       float u=sinf(a),v=-cosf(a);
       float fade=hit?clamp(g.drain*4,0.f,1.f):.82f;
       for(float i:{-1.f,1.f}){
          line(720+u*87,mid()+v*87,720+u*76-i*v*12,mid()+v*76+i*u*12,ink,5,.68f*fade);
          line(720+u*87,mid()+v*87,720+u*76-i*v*12,mid()+v*76+i*u*12,hit?0xf89ea8:0xffab74,2.8,fade);
       }
   }
   if(g.perfect>0){
      float a=clamp(g.perfect*4,0.f,1.f);
      float y=mid()-115-(1.04-g.perfect)*13;
      float cx=atlas?806:720;rect(cx-129,y-15,258,31,ink,.75*a);
      text(g.saved>.01?fmt("완벽 회피   ·   패트로누스 −%.1f초",g.saved):@"완벽 회피",cx,y,16,mint,.5,4,0,a);
   }else if(g.drain>0){
      float a=clamp(g.drain*3,0.f,1.f);
      rect(663,mid()-141,114,30,ink,.82*a);
      text(@"영혼 흡수",720,mid()-126,16,0xd9edff,.5,4,1.4,a);
   }
   dot(720,mid(),2.4,ink,.85);dot(720,mid(),1.7,white);
   for(int i=0;i<4;i++){
      P p=rot(i*kPi/2);line(720+p.x*8,mid()+p.y*8,720+p.x*13,mid()+p.y*13,white,1.2,.86);
   }
 }
 void rewards(const Game&g){
   float t=H-120;
   for(int j=0;j<3;j++){
       int i=g.choices[j];float l=377+337*j;
       bool on=hit(PICK)==j;
       C tint=i==5?mint:(i==4||i==7)?amber:(i==2||i==3)?0xdbc4ff:ice;
       panel(l,t,326,101,on?white:tint,.94);
       if(on)rect(l+1,t+1,324,99,tint,.18);
       line(l+14,t+44,l+311,t+44,tint,1,.28);
       rect(l+12,t+11,29,28,tint,.96);
       text(fmt("%d",j+1),l+26,t+25,18,ink,.5,3);
       auto &item=lore::training[i];
       text(item.name,l+52,t+25,20,white,0,4);
       text(fmt("%d단계",g.skills[i]+1),l+310,t+25,14,tint,1,4);
       NSString* effect=i==6?fmt("은빛 사슴 수호   %.0f초 → %.0f초",ward_duration(g.skills[i]),ward_duration(g.skills[i]+1)):item.effect;
       text(effect,l+15,t+61,16,tint,0,4);
       text(item.detail,l+15,t+84,14,snow);
   }
   rect(1044,H-153,333,30,ink,.89);
   text(fmt("강화 %d회    ·    숫자 1~3  또는  ⌥ 누른 채 클릭",g.pending),1210,H-138,14,amber,.5,4);
 }
 void menu(Game const&g){
   float c=mid();
   rect(0,0,1440,H,ink,.78);
   bool pause=g.mode==PAUSE;
   text(@"HOGWARTS SURVIVAL",720,c-180,15,amber,.5,2,4.1);
   text(pause?@"일시 정지":@"디멘터의 키스",720,c-122,44,white,.5,1);
   text(fmt("생존 %@    ·    디멘터 %d마리 격퇴    ·    완벽 회피 %d회    ·    방어술 Lv. %d",timer(int(g.time)),g.kills,g.dodged,g.level),720,c-61,18,amber,.5);
   text(fmt("수호신의 빛   %.2f초 간격      ·      동시 공격 %d      ·      연쇄 %d      ·      수호 %.0f초 / 재사용 %.1f초",.59*pow(.83,g.skills[1]),1+g.skills[2],g.skills[3],ward_duration(g.skills[6]),9.-1.4*g.skills[6]),720,c-14,16,snow,.5);
   button(562,c+36,316,62,pause?@"계속하기":@"다시 도전",pause?@"ESC":@"↵");
   text(pause?@"다시 시작    R":@"첫 화면으로    Esc",720,c+133,19,hit(g.mode)==1?amber:snow,.5);
   if(pause)text(@"첫 화면으로",720,c+184,18,hit(g.mode)==2?amber:snow,.5);
   text(muted?@"M   전체 소리 꺼짐":musicOn?@"M   전체 소리 켜짐       N   배경음악 켜짐":@"M   전체 소리 켜짐       N   배경음악 꺼짐",720,H-121,16,white,.5,4);
   text(@"R   탑승과 착륙      ·      비행 중  Space   상승     C   하강     Q   회피      ·      강화  1 / 2 / 3",720,H-80,16,amber,.5,4);
   text(@"WASD   이동       마우스   시점       Space   회피       E   익스펙토 패트로눔       Q   계단 회전       Tab   비밀 지도       F   전체 화면",720,H-46,16,snow,.5);
 }
 unsigned char* draw(Game const&g,int w,int h){
   H=1440.f*h/w;
   pixels.resize(w*h*4);memset(pixels.data(),0,pixels.size());
   auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
   cg=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,space,uint32_t(kCGImageAlphaPremultipliedLast)|uint32_t(kCGBitmapByteOrder32Big));
   CGColorSpaceRelease(space);CGContextTranslateCTM(cg,0,h);CGContextScaleCTM(cg,w/1440.,-w/1440.);
   [NSGraphicsContext saveGraphicsState];
   [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES]];
   if(g.mode==TITLE)home();else if(g.mode==LIVE){
     live(g);
     if(atlas)plan(g);
     if(g.pending>0)rewards(g);
   }else menu(g);
   [NSGraphicsContext restoreGraphicsState];CGContextRelease(cg);
   return pixels.data();
 }
};
}
