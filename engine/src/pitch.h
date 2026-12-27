// Included in Grounds. All lengths in metres. The ellipse, entrances, slopes
// and goal locations match the collision geometry in paths.rs.
 enum{TURF=66,FABRIC=67,FLAG=68,TRIM=69,HOOP=70};
 P house(int h,bool alt=false){
    static const P main[]={vec(.54,.017,.028),vec(.007,.212,.126),vec(.015,.084,.39),vec(.83,.384,.029)};
    static const P light[]={vec(.92,.407,.054),vec(.61,.69,.68),vec(.72,.387,.173),vec(.017,.014,.011)};
    return alt?light[h%4]:main[h%4];
 }
 void pennant(P p,P side,float w,int h){
    rod(p-Z*2.98,p+Z*.34,.072,GILT);
    m.ell(p+Z*.39,vec(.124,.124,.176),ivory,HOOP,8,5);
    auto edge=[&](float t,float u){
       float notch=.31*min(u,1-u)*2.f;
       return p+side*(w*t*(1-notch))-Z*(w*(.44*u+.12*t*t))+
                  cross(side,Z)*(.11f*w*sinf(t*8.4f)*t);
    };
    for(int i=0;i<15;i++)for(int j=0;j<4;j++){
       float t=i/15.f,b=(i+1)/15.f,q=j*.25f,v=q+.25;
       P color=house(h,j==0||j==3);
       size_t first=m.v.size();
       m.quad(edge(t,q),edge(b,q),edge(b,v),edge(t,v),color,FLAG);
       for(size_t k=first;k<m.v.size();k++)m.v[k].c.w=(k-first==0||k-first==3||k-first==5)?t:b;
    }
 }
 void viewingTower(P p,P r,P front,int h,float height){
    float w=4.62f;
    // Four-storey house box with canvas panels and a steep pavilion roof.
    slab(p+Z*(height*.5),r*w,front*w,Z*height,EBONY);
    for(int side=0;side<4;side++){
       P o=p+front*(w*.5+.034);
       auto panel=[&](float u,float v){return o+r*(u*w)+front*(.074*sinf(u*tau*6)+.17)+Z*(height*v);};
       for(int x=0;x<18;x++)for(int j=0;j<10;j++){
          float a=x/18.f-.5,b=a+1.f/18,y=j*.1;
          m.quad(panel(a,y),panel(b,y),panel(b,y+.1),panel(a,y+.1),house(h,(x/6+j)%2),FABRIC);
       }
       for(float s:{-1.f,1.f}){
          P u=o+r*(s*w*.499)+front*.16;
          rod(u,u+Z*(height+3.01),.147,EBONY,6);
          rod(u+Z*(height+2.91),u+Z*(height+3.55),.09,GILT,6);
       }
       P top=o+Z*height;
       for(float z:{.04f,.28f,1.22f,2.93f})
          slab(top+front*.22+Z*z,r*(w+.56),front*.43,Z*(z<.15?.32:.143),z==.28f?GILT:OAK);
       for(int k=-4;k<=4;k++){
          P o=top+r*(k*.53)+front*.21;
          rod(o+Z*.33,o+Z*1.28,.048,BASE,5);
       }
       P ledge=top+front*.24+Z*2.91;
       P peak=p+Z*(height+7.6);
       for(int k=0;k<6;k++){
           P a=ledge+r*((k-3)*.91),b=a+r*.91;
           m.tri(a,b,peak,house(h,k%2),FABRIC);
           m.tri(a,b,(a+b)*.5-Z*.52,house(h,k%2),FABRIC);
       }
       P tmp=r;r=front;front=-tmp;
    }
    slab(p+Z*(height+.03),r*5.47,front*5.47,Z*.28,OAK);
    P lampBase=p+front*2.43+Z*(height+1.58);
    for(float u:{-1.74f,1.74f})lamp(lampBase+r*u,.74);
    pennant(p+Z*(height+9.83),normalize(X-.24*Y),3.8,h);
 }
 void goals(P center){
    for(float s:{-1.f,1.f})for(int j=-1;j<=1;j++){
        P root=center+Y*(41*s)+X*(6*j);
        float height=j==0?11.78f:j<0?8.64f:7.09f;
        float radius=1.62;
        P mid=root+Z*height;
        m.cone(root,root+Z*.56,.568,.412,ivory,BASE,16);
        m.cone(root+Z*.54,mid-Z*radius,.203,.101,ivory,HOOP,15);
        for(float h:{.58f,.83f,height-radius-.48f,height-radius-.24f})
           m.cone(root+Z*h,root+Z*(h+.14),h>1?.181:.267,h>1?.165:.259,ivory,GILT,15);
        for(int i=0;i<56;i++){
           auto rim=[&](float a){return mid+(X*cosf(a)+Z*sinf(a))*radius;};
           rod(rim(i*tau/56),rim((i+1)*tau/56),.125,HOOP,9);
        }
        for(int k=0;k<4;k++){
           float a=k*tau/4;
           m.ell(mid+(X*cosf(a)+Z*sinf(a))*radius,vec(.15,.15,.15),ivory,GILT,8,6);
        }
    }
 }
 void stands(P center){
    constexpr int sides=96;
    auto boundary=[&](float a,float off){
        return center+vec((30+off)*cosf(a),(54+off)*sinf(a),0);
    };
    for(int i=0;i<sides;i++){
       float a=i*tau/sides,b=(i+1)*tau/sides;
       P from=boundary(a,0),to=boundary(b,0),p=(from+to)*.5;
       P r=normalize(to-from),front=cross(Z,r);
       P back=boundary(a,6.3);
       int h=((i+6)/12)%4;
       bool gate=(i>=70&&i<=73)||(i>=47&&i<=48);
       if(!gate){
           slab(p+Z*.71,(to-from)*1.03,front*.28,Z*1.73,OAK);
           for(float z:{.21f,1.52f})rod(from+Z*z,to+Z*z,.123,BASE,6);
           for(int k=0;k<9;k++){
              float z=1.54+.424*k;
              P o=boundary(a,k*.69),q=boundary(b,k*.69);
              P x=boundary(a,(k+1)*.69),y=boundary(b,(k+1)*.69);
              m.quad(o+Z*(z-.412),q+Z*(z-.412),q+Z*z,o+Z*z,ivory,EBONY);
              m.quad(o+Z*z,q+Z*z,y+Z*z,x+Z*z,ivory,OAK);
              rod(o+Z*(z+.045),q+Z*(z+.045),.081,k%3==0?BASE:OAK,5);
           }
           rod(from,from+Z*1.72,.121,EBONY,6);
           if(i%3==1)brazier(p+Z*1.54,1.29);
           if(i%3==0){
              P v=p+front*.17+Z*1.51;
              m.quad(v-r*.67,v+r*.67,v+r*.67-Z*.95,v-r*.67-Z*.95,house(h),FABRIC);
              m.tri(v-r*.67-Z*.95,v+r*.67-Z*.95,v-Z*1.31,house(h,true),FABRIC);
           }
       }else{
          P q=boundary(b,6.3);
          m.quad(from+Z*5.35,to+Z*5.35,q+Z*5.35,back+Z*5.35,ivory,OAK);
          slab(p+Z*5.56,(to-from)*1.03,front*.62,Z*.98,BASE);
       }
       m.quad(back+Z*5.18,boundary(b,6.3)+Z*5.18,boundary(b,6.3)+Z*6.4,back+Z*6.4,house(h),FABRIC);
       rod(back+Z*6.4,boundary(b,6.3)+Z*6.4,.116,OAK);
       if(i%2==0&&i!=48&&i!=72)rod(back-Z*2,back+Z*6.46,.124,EBONY);
       if(i%6==3){
          P t=boundary(a,4.24);
          viewingTower(t,r,front,((i/6)+2)%4,10.2f+3.1f*dice(i+17));
       }else if(i%6==0&&i!=72&&i!=48)
          pennant(back+Z*8.98,normalize(X+Y*.19),2.92,h);
    }
    for(P d:{-Y,-X}){
       P r=cross(d,Z),q=center+d*(d.y?54.f:30.f);
       float w=d.y?4.02:3.71;
       for(float side:{-1.f,1.f}){
          P v=q+r*(side*w);
          column(v,.32,5.49);
          torch(v+Z*3,-d);
          wall(v+d*3.01,d,6.05,5.42,.34,BASE);
       }
       arch(q+Z*3.28-d*.32,r,w,2.14,.21);
       slab(q+d*3.15+Z*5.38,r*(2*w+.24),d*6.95,Z*.33,OAK);
       for(float h:{5.33f,6.47f})rod(q+Z*h-r*(w+.084),q+Z*h+r*(w+.084),.111,GILT);
       for(int k=0;k<4;k++){
          P v=q+r*(w*(k*.5-.75))-d*.44+Z*6.4;
          m.quad(v-r*.8,v+r*.8,v+r*.8-Z*.95,v-r*.8-Z*.95,house(k),FABRIC);
          m.tri(v-r*.8-Z*.95,v+r*.8-Z*.95,v-Z*1.47,house(k,true),FABRIC);
       }
    }
 }
 void causeway(){
    // A direct diagonal approach, with parapets continuing into the south gateway.
    for(int i=0;i<14;i++){
       P q=vec(-46,-16,0)+vec(-26,28,0)*(i/14.f);
       P step=vec(-26,28,0)/14.f;
       slab(q+step*.5-Z*.54,X*8.25,step,Z*1.06,BASE);
       deck(q+step*.5,X*8.25,step);
       for(float s:{-1.f,1.f}){
          P v=q+X*(s*4);
          slab(v+step*.5+Z*.42,step,X*.41,Z*.89,BASE);
          slab(v+step*.5+Z*.91,step,X*.53,Z*.13,LIME);
          if(i%4==2)brazier(v+Z*.92,1.62);
          if(i%4==0){
             column(v-X*(s*.52)-Z*18,.58,17.22);
             if(i>0)pennant(v+Z*5.32,X*float(s),2.54,i/4);
          }
       }
    }
    brick(vec(-72,16,-.51),8.24,8.1,1.,BASE);deck(vec(-72,15.4,.014),X*8.24,Y*9.34);
    deck(vec(-128,62.5,0),X*8,Y*27);
    brick(vec(-128,62.5,-9.53),8,27,19.04,BASE);
    deck(vec(-112,72,0),X*24,Y*8);
    brick(vec(-112,72,-9.53),24,8,19.04,BASE);
    for(float x:{-132.f,-124.f}){
       float len=x< -130?27.f:19.f;
       rail(vec(x,49,0),vec(x,49+len,0),36);
       for(int j=0;j<3;j++)brazier(vec(x,52+j*7,0));
    }
    for(float y:{68.f,76.f}){
       float start=y<70?-124:-132;
       rail(vec(start,y,0),vec(-102,y,0),36);
       for(int j=0;j<3;j++)brazier(vec(-122+j*7,y,0));
    }
    for(int i=0;i<96;i++){
       P v=vec(-128,1+(i+.5)*.5,-18+.1875*(i+1));
       brick(v-Z*.262,8,.504,.49,BASE);
       brick(v-Z*.054,8.06,.536,.109,LIME);
    }
    for(float s:{-1.f,1.f}){
       P v=vec(-128+3.82*s,1,-18);
       slab(v+Y*24+Z*9,Y*48+Z*18,X*.44,Z*1.69,BASE);
       slab(v+Y*24+Z*9.93,Y*48+Z*18,X*.62,Z*.18,LIME);
       for(int i=0;i<8;i++){
          P o=v+(Y*6+Z*2.25)*(i+.5f);
          brazier(o+Z*.97,1.47);
          P bottom=o;bottom.z=-20;
          rod(bottom,o-Z*.29,.65,MASON,9);
       }
    }
    slab(vec(-128,25,-9.73),X*8,Y*48+Z*18,Z*.76,BASE);
 }
 void stadium(){
    P center=vec(-72,72,0);
    m.cone(center-Z*20,center-Z*.11,31.2,30.5,ivory,BASE,64);
    for(int i=0;i<128;i++){
       auto edge=[&](int k){return center+vec(36.7*cosf(k*tau/128),60.7*sinf(k*tau/128),0);};
       P q=edge(i),r=edge(i+1);
       m.tri(center,q,r,ivory,TURF);
       m.quad(q,r,r-Z*22,q-Z*22,ivory,CRAG);
    }
    // Individual short blades break up the markings and catch glancing light.
    for(int i=0;i<23040;i++){
       float y=52.7f*(2*dice(3*i+1)-1);
       float x=29.5f*sqrtf(1-sq(y/54))*(2*dice(3*i+2)-1);
       P p=center+vec(x,y,-.007),r=rot(i*8.281f)*.013f;
       P c=vec(.124,.235,.064)*(.59+.7*dice(i+31));
       for(int j=-1;j<=1;j++){
          P l=p+r*j;
          m.tri(l-r,l+r,l+X*.036+Z*(.033+.051*dice(i+j*66))+r*j*.87,c,71);
       }
    }
    causeway();stands(center);goals(center);
    for(int i=0;i<87;i++){
       float a=i*tau/87;
       P q=center+vec(cosf(a)*(41+7*dice(i)),sinf(a)*(65+7*dice(i+63)),0);
       if(q.x> -32||q.y<23||fabs(q.y-72)<10)continue;
       m.ell(q-Z*12,vec(6,7,9),ivory,CRAG,8,6);
       pine(q-Z*4,10+11*dice(i*9),i+1234);
    }
 }
