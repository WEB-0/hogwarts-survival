const {sin,cos,PI,abs,min,max,hypot,pow}=Math;
export const clamp=(x,l=0,h=1)=>max(l,min(h,x)),smooth=x=>(x=clamp(x),x*x*(3-2*x));
export const add=(p,v,f=1)=>[p[0]+f*v[0],p[1]+f*v[1],p[2]+f*v[2]],
 sub=(p,v)=>add(p,v,-1),scale=(p,f)=>[p[0]*f,p[1]*f,p[2]*f],
 dot=(p,v)=>p[0]*v[0]+p[1]*v[1]+p[2]*v[2],unit=p=>scale(p,1/max(.000001,hypot(...p))),
 cross=(p,q)=>[p[1]*q[2]-p[2]*q[1],p[2]*q[0]-p[0]*q[2],p[0]*q[1]-p[1]*q[0]],
 lerp=(p,q,x)=>add(p,sub(q,p),x),Z=[0,0,1],rot=a=>[cos(a),sin(a),0],
 mat=(p,x,y,z,r=1)=>[...scale(x,r),0,...scale(y,r),0,...scale(z,r),0,...p,1],
 xyz=e=>[e.x,e.y,e.z];
const palette=[[2.5,.24,.055],[.055,1.3,2.7],[1.43,.15,2.9],[3.68,.68,.07]],
 cyan=[.15,2.38,4.12],fire=[3.72,1.01,.16],aqua=[.125,1.73,1.51],white=[.64,1.04,1.6],TAU=PI*2;
export const racks=[[-70.95,9.28,1.12],[-111,73.38,1.12]];
export function camera(g,t,ar){
 const title=!g.mode,fly=g.flying,x=g.x,y=g.y;
 const yaw=title?1.713+.031*sin(t*.23):g.yaw, walk=min(1,hypot(g.vx,g.vy)/5);
 const swing=smooth(g.swing)*PI/2;
 let pitch=title?.286:g.pitch+g.hurt*.018*sin(t*71)+g.cast*.023;
 if(!title&&(g.stair>=0||(g.zone==5&&y< -39&&y> -60))){
  const a=g.stair<0?PI:PI-g.stair*PI*.5-swing;
  const f=g.stair<0?min(-y-39,60+y):11-abs(x*sin(a)+(y+64)*cos(a));
  pitch+=.193*clamp(f*.5)*cos(yaw-a)*clamp(1-abs(pitch)*.99);
 }
 const bob=fly?.042*sin(t*2.4):sin(2*g.walk)*.028*walk;
 const eye=title?[-160.21,-32.16,-16.29]:[x,y,g.ground+1.7+bob];
 const fw=[sin(yaw)*cos(pitch),cos(yaw)*cos(pitch),sin(pitch)];
 const side=[cos(yaw),-sin(yaw),0],bank=fly?g.bank*.106:0;
 const rt=add(scale(side,cos(bank)),cross(side,fw),sin(bank)),up=cross(rt,fw);
 const fov=(title?52:fly?62+walk*2.5:55)+g.dodge*31;
 const focus=1/Math.tan(fov*PI/360)*min(1,ar/1.55);
 const dir=p=>add(add(scale(rt,p[0]),fw,p[1]),up,p[2]);
 const at=(x,y,z)=>add(eye,dir([x,y,z]));
 const force=g.cast/.247,age=g.nova>0?g.stag.age:0;
 const draw=smooth((age-.105)/.54)*(1-smooth((age-1.09)/.73)),lift=sin(PI*smooth(age/.38));
 const run=fly?0:walk,grip=at(.241+sin(g.walk)*.012*run+.047*draw,.589-.026*force-.055*draw,-.136+.004*sin(t*2.18)+.008*run*cos(2*g.walk)+.013*force-.035*draw);
 const U=unit([-.347-.093*force+.318*draw,.84,.227+.123*force+.086*lift-.139*draw]),V0=unit(cross(U,Z)),W=cross(V0,U);
 const a=-.237+.068*sin(t*1.4)+force*.167,V=add(scale(V0,cos(a)),W,sin(a));
 const glove=mat(grip,dir(V),dir(U),dir(cross(V,U)),.00151);
 const tip=title?add(eye,Z,-10):add(grip,dir(U),420*.00151);
 const floor=title||fly||x< -64?-18.77:g.layer*7.2;
 const bd=unit(dir([.142,1,.044+.022*sin(t*2.6)])),bc=unit(cross(up,bd));
 const broom=mat(at(-.323,.069,-.54),bd,bc,cross(bd,bc));
 const f=g.stag,k=f.scale,out=smooth(age/.46),front=unit([f.dx,f.dy,0]);
 const base=lerp(add(tip,Z,-k*1.35),add(xyz(f),Z,1.70-1.575*k+(fly?0:clamp(f.pitch*1.6,-.106,.182))),out);
 const deer=mat(base,front,cross(Z,front),Z,k);
 const chest=add(add(base,front,.27*k),Z,1.35*k);
 const source=[g.sx-x,g.sy-y,0];
 const frame=new Float32Array([floor,t,swing,0,0,0,0,0,...eye,focus,...fw,ar,...rt,0,...up,0,
  g.hurt/.45,g.dodge/.175,g.heal/.75,force,...tip,g.nova,...chest,age,g.drain/.82,dot(source,rt),dot(source,fw),g.perfect]);
 return {eye,ar,rt,fw,up,focus,floor,frame,glove,broom,tip,t,title,at,age,force,deer,chest,base};
}
export function actors(game,c,fx,light,route,low){
 const g=game.g,{eye,rt,fw,up,tip,t,title,at,force,base,chest}=c;
 const list=[],shadows=[],data=fx;
 let offset=0;
 function put(p,r,q,col,k,line){
  if(offset+11>data.length||k<.0001)return;
  data[offset++]=p[0];data[offset++]=p[1];data[offset++]=p[2];data[offset++]=r;
  data[offset++]=q[0];data[offset++]=q[1];data[offset++]=q[2];
  data[offset++]=col[0]*k;data[offset++]=col[1]*k;data[offset++]=col[2]*k;data[offset++]=line;
 }
 const glow=(p,r,col,k=1)=>put(p,r,Z,col,k,0);
 const arc=(p,q,r,col,k=1)=>put(p,r,q,col,k,1);
 const ring=(o,r,col,k=1,w=.037,N=48)=>{
   let a=add(o,rot(0),r);
   for(let j=1;j<=N;j++){const b=add(o,rot(j*TAU/N),r);arc(a,b,w,col,k);a=b}
 };
 function wraith(p,phase,size,kind=0,hit=0,fear=0){
  const d=sub(p,eye),z=dot(d,fw);
  if(z< -2||abs(dot(rt,d))>z*c.ar/c.focus+3.6*size||abs(dot(up,d))>z/c.focus+3.9*size)return;
  const range=hypot(...d)/size,theta=Math.atan2(d[1],d[0])+.113+.22*sin(phase+t*1.09);
  const back=rot(theta),side=cross(back,Z),roll=.143*sin(phase+t*1.32),lean=.1*sin(phase+t*1.91)+(kind==1?.4:0);
  const b=add(scale(back,cos(lean)),Z,sin(lean)),u=cross(side,b),r=add(scale(side,cos(roll)),u,sin(roll));
  const mdl=mat(p,r,b,cross(r,b),size);
  const lod=range<(low?3.7:6)?11:range<(low?7.3:11)?12:13;
  list.push({lod,mdl,motion:[phase,hit,kind===1?1:0,fear]});
  if(kind>=3){
    const color=palette[kind===4?3:2];
    for(let j=0;j<25;j++){
     let a=j*2.39+t*(j%2?1:-1),v=add(add(p,rot(a),1.1+.42*sin(4*j/25+t)),Z,j/7-1.9);
     glow(v,.216,color,.55);arc(v,add(add(v,Z,.13),rot(a+1.57),.16),.018,color,.8);
    }
    glow(add(p,Z,.9),3.37,color,.1);
    if(kind===4){
     const o=add(p,Z,1.32);ring(o,1.61,color,.86);
     for(let i=0;i<13;i++){let a=i*TAU/13+t*.65,v=add(o,rot(a),1.61),q=add(add(v,rot(a),.43),Z,.76+.18*cos(i*11));arc(v,q,.054,color);glow(q,.57,color,.7)}
    }
  }
  if(hit>0||fear>0)glow(p,1.2*size,cyan,hit*.34+fear*.18);
 }
 if(title){
    wraith(at(2.53*min(1,c.ar/1.74),5.83,.29+.136*sin(t)),1.23,1.33);
    for(let j=0;j<3;j++)wraith(at(sin(j*2.36+t*.157)*4.8-1.25,11+j*3.5,1.36+sin(j+1.6*t)*1.28),j*3.2,.97);
 }else{
   for(let e of g.enemy){
     if(e.hp<=0)continue;
     const size=[1,.83,1.19,1.77,2.17][e.kind]*min(1,.1+e.age*2.53);
     if(shadows.length<64&&hypot(e.x-g.x,e.y-g.y)<19)shadows.push(e.x,e.y,size*.86,0);
     wraith(xyz(e),e.phase,size,e.kind,e.hit/.16,e.fear);
   }
   for(let e of g.dead)if(e.hit>0){
     let amount=clamp(1-e.hit/(e.fear>0?.84:.44),.002,1);
     const p=add(xyz(e),[e.fx,e.fy,.16],(e.fear>0?3.49:0)*amount);
     wraith(p,e.phase,[1,.83,1.19,1.77,2.17][e.kind]*(1-.14*amount),0,-amount);
   }
   glow(tip,.049+.131*force,cyan,.19+.53*force);glow(tip,.014+.018*force,[.74,1.1,1.4]);
   for(let gem of g.drops)if(gem.worth>0){
     let p=add(xyz(gem),Z,.39+.13*sin(4*t+gem.x)),k=gem.worth>1?.18:.104,col=gem.worth>1?fire:aqua;
     glow(p,k*6,col,.42);arc(add(p,Z,-k*1.2),add(p,Z,k*1.3),k*.62,col,1.6);
   }
   for(let ray of g.rays)if(ray.life>0){
     const a=ray.h1< -500?tip:[ray.x,ray.y,ray.h1],b=[ray.tx,ray.ty,ray.h2];
     let f=ray.life/.209*(dot(fw,sub(b,eye))<.44?.288:1);
     glow(b,1.28,cyan,f*.61);glow(b,.37,cyan,f*2.4);
     for(let j=0;j<3;j++){
      let prev=a;
      for(let i=1;i<=23;i++){
        const u=i/23,tw=ray.phase+j*3.2-u*12+t*21,spread=sin(PI*u)*(j?.117:.038);
        let q=add(add(lerp(a,b,u),rt,spread*(cos(tw)+.39*sin(5*tw))),up,spread*(sin(tw)+.26*sin(tw*3)));
        if(ray.h1< -500)q=add(q,fw,2.462*u*(1-u));
        const k=(.0055+.024*u)*(.37+.63*f);
        arc(prev,q,k*(j?.22:1),j?cyan:[2.3,6,9],f);if(!j)glow(q,k*13,cyan,.105*f);
        prev=q;
      }
     }
   }
   for(let p of g.sparks)if(p.ttl>0){
     const f=p.ttl/p.start,v=xyz(p),col=p.kind===2?fire:p.kind===1?[.43,1.85,2.8]:cyan;
     arc(v,add(v,[p.vx,p.vy,p.vz],-.036),.012+.013*f,col,1.4*f);glow(v,.165,col,.27*f);
   }
   if(g.nova>0){
     const b=g.stag,front=[b.dx,b.dy,0],across=cross(Z,front),f=smooth(g.nova/.64)*smooth(b.age/.36),burst=b.burst;
     glow(chest,2.42*b.scale,white,.52*f);
     if(burst<.85)ring(add(base,Z,.19),burst*6.4,white,(1-burst/.85)*1.4,.04);
     for(let i=0;i<(low?82:179);i++){
       const u=(i*.7813+t*.71)%1,a=i*2.39+t*2,r=.32+1.21*u;
       const q=add(add(add(chest,front,-u*(3.4+sin(i)*1.13)*b.scale),across,cos(a)*r*b.scale),Z,(sin(a)*r-.25*u)*b.scale);
       glow(q,.042+.127*u,white,2.1*f*pow(1-u,.72));
       if(i%6===0)arc(q,add(q,front,-.143),.009,white,.7*f);
     }
     if(b.age<.54)arc(tip,chest,.019,white,.8);
   }
   for(const a of g.duel)if(a.boss>=0&&(a.windup>0||a.impact>0)){
      const col=palette[a.pattern],r=a.radius,o=add(xyz(a),Z,.16),u=clamp(a.windup/max(.01,a.duration));
      const bright=1.2+sin(t*19)*.32+max(0,a.impact)*4;
      if(a.pattern%2){
       let axis=[a.ax,a.ay,0];
       for(let j=0;j<(a.pattern===3?2:1);j++){
         let v=cross(axis,Z),p=add(o,axis,a.pattern===3?-a.span:0),q=add(o,axis,a.span);
         for(let s of [-1,1])arc(add(p,v,s*r),add(q,v,s*r),.085,col,bright);
         for(let k=0;k<19;k++){
           const m=lerp(p,q,k/18);arc(add(m,v,-r),add(m,v,r),.038,col,bright*.43);glow(m,2,col,.16*bright);
           if(a.impact>0)arc(m,add(m,Z,3.6),.18,col,bright);
         }
         axis=v;
       }
      }else{
        ring(o,r,col,bright,.083);if(a.pattern==2)ring(o,a.span,col,bright,.079);
        ring(o,(a.pattern==2?a.span*(1-u):0)+r*u,col,bright*.76,.046);
        for(let k=0;k<28;k++){let p=add(o,rot(k*TAU/28),r);glow(p,1.21,col,bright*.5);if(a.impact>0)arc(p,add(p,Z,2.93),.092,col,bright)}
      }
   }
   if(!g.owns)for(let o of racks)if(hypot(...sub(eye,o))<30){
      const col=g.level>=10?fire:white;
      glow(o,1.7,col,.13);
      for(let j=0;j<25;j++){let u=(j*.137+t*.41)%1;glow(add(add(o,rot(t+j*4.5),.4),Z,u-.5),.084,col,sin(u*PI))}
   }
   if(route&&route.goal>=0)trail(game,route,t,glow,arc);
 }
 for(let p of light){
   const x=p[0]-eye[0],y=p[1]-eye[1],z=p[2]-eye[2];
   const d=fw[0]*x+fw[1]*y+fw[2]*z;if(d<.1||x*x+y*y+z*z>3100||abs(rt[0]*x+rt[1]*y+rt[2]*z)>d*c.ar/c.focus+3.1)continue;
   const size=p[3];
   if(size>0){glow(p,size*2.83,fire,.15+.019*sin(t*11.4+p[1]*23));glow(p,size*.77,fire,.273)}
   else {let k=.84+.143*sin(p[0]*87+11*t+p[1]);glow(p,.61*k,fire,.16);glow(p,.157*k,fire,.41)}
 }
 if(eye[0]>-50)for(let side of [-1,1]){
   for(let j=0;j<10;j++){const p=[side*8.77,(j-4.5)*5.7,4.71];glow(p,3.14,fire,.29+.028*sin(t*11+j));glow(p,1.22,fire,.23)}
   for(let y of [-11.4,11.4])glow([8.77*side,y,.79],3.05,fire,.3);
 }
 return {list,shadows,count:offset/11};
}
function trail({g,e},path,t,glow,arc){
 let walked=0,end=path.wait>=0?path.wait:path.count-1;
 for(let j=1;j<=end&&walked<48;j++){
   const a=path.points[j-1],b=path.points[j],s=b.via,l=hypot(a.x-b.x,a.y-b.y),n=Math.ceil(l*6);
   let prev;
   for(let k=0;k<=n&&n;k++){
     const x=a.x+(b.x-a.x)*k/n,y=a.y+(b.y-a.y)*k/n,d=walked+l*k/n;
     const ang=PI-(s-3+smooth(g.swing))*PI/2;
     const h=s===5?clamp((-y-39)/21)*7.2+.245:s>=3?e.stair_surface(s-3,x*sin(ang)+(y+64)*cos(ang))+.247:s>0?7.2*s+.084:e.outside_height(x,y)+(x< -120&&y>=1&&y<=49?.238:.092);
     const p=[x,y,h],w=clamp(d-.57)*clamp((48-d)*.16),pulse=pow(.5+.5*cos((d-path.metres-2.2*t)*2.26),8);
     if(prev&&w>0){
       arc(prev,p,.045,[2.64,1.23,.26],w*(.57+pulse));
       glow(p,.38,fire,w*(.34+.58*pulse));
       if(k%2===0)glow(add(p,[.17*sin(k*19),.18*cos(k*13),.17+.11*sin(t*3+k)]),.095,[2.94,1.81,.52],w);
     }
     prev=p;
   }
   walked+=l;
 }
}
