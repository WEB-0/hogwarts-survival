import {metal} from './material.js';
const head=`#version 300 es
precision highp float;
precision highp int;
precision highp sampler2DArray;
precision highp sampler2D;
struct View{vec4 eye,axis,r,u;};
struct State{vec4 info,screen;View play;vec4 fx,tip,shock,impact;};
layout(std140) uniform Frame {State s;};
struct ObjectIn {vec3 pos;vec3 n;vec4 col;float material;float arm;vec3 local;};
uniform bool reflectOn;
#define saturate(v) clamp(v,0.,1.)
const float pi=3.14159265359;
vec4 project3(vec3 p){
 if(s.info.w>.5)p.z=2.*s.info.x-p.z;
 vec3 v=p-s.play.eye.xyz;float d=dot(v,s.play.axis.xyz);
 return vec4(vec2(dot(s.play.r.xyz,v)/s.play.axis.w,dot(s.play.u.xyz,v))*s.play.eye.w,d-.086,d);
}
`;
const vary=`out vec3 wp,wn,lp;out vec4 col;flat out vec2 cls;`;
const vert=head+vary+`
layout(location=0) in vec3 fp;
layout(location=1) in vec2 tags;
layout(location=2) in vec3 normal;
layout(location=3) in vec4 pigment;
uniform vec3 lo,span;
uniform mat4 model;
uniform vec4 motion;
uniform int role;
void main(){
 vec3 p=lo+fp*span,n=normal;
 lp=p;float mat=tags.x,tag=tags.y;
 col=vec4(pow(pigment.yzw*2.276785714,vec3(2.)),0.);
 if(role==0){
  if(tag>2.5&&tag<5.5){
    float f=(tag!=4.?1.-smoothstep(0.,.021,s.info.z):0.)+(tag!=3.?smoothstep(1.55,1.57079,s.info.z):0.);
    p.z=mix(p.z,round(p.z/7.2)*7.2-.194,f);
  }else if(tag==1.||tag==2.){
    float a=s.info.z+(tag-1.)*1.57079633;
    mat2 rot=mat2(cos(a),sin(a),-sin(a),cos(a));
    p.xy=rot*(p.xy+vec2(0.,64.))-vec2(0.,64.);n.xy=rot*n.xy;
  }
  if(mat==68.){
    p.y+=.31*pigment.x*sin(p.x*2.38+p.y*.5-s.info.y*3.1);
    p.z+=.126*pigment.x*sin(4.*p.x-s.info.y*4.9);
  }
 }else{
   if(role==2){
     float t=s.info.y*2.68+motion.x*3.1, f=smoothstep(-.35,2.15,-p.z);
     float trail=f*(1.+.55*motion.z);
     p.x+=trail*(.26*sin(t+p.z*2.32)+.083*sin(t*2.7+p.z*6.+p.x*3.));
     p.y+=trail*(.31*cos(t+p.x*3.+p.z)+.14*sin(p.z*3.45-t)+motion.z*.51);
     p.z+=trail*(.128*sin(t*.93+lp.x*3.)+.072*cos(t*2.1+lp.y*4.));
     p.y-=smoothstep(.25,1.14,lp.z)*.047*cos(t);
     col.w=motion.y;
   }
   p=(model*vec4(p,1.)).xyz;n=normalize(mat3(model)*n);
 }
 cls=vec2(mat,role==1?1.:-tag);wp=p;wn=n;
 gl_Position=project3(p);
 if(role==1)gl_Position.z=gl_Position.w*(-.46+.38*gl_Position.w);
}`;
const deer=head+vary+`
layout(location=0) in vec4 rest;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 joints;
layout(location=3) in vec4 weights;
uniform mat4 bones[18],model;
void main(){
 lp=rest.xyz;
 mat4 skin=model*(weights.x*bones[0]+weights.y*bones[1]+weights.z*bones[int(joints.z)]+weights.w*bones[int(joints.w)]);
 wp=(skin*vec4(lp,1.)).xyz;wn=mat3(skin)*normal;col=rest;cls=vec2(16.,0.);
 gl_Position=project3(wp);
}`;
const frag=head+vary.replaceAll('out ','in ')+`
out vec4 pixel;
uniform sampler2DArray img,bumps;
uniform sampler2D sky,reflected,lamps;
uniform vec4 shadows[16];
uniform int count;
vec4 fetchLight(int k){return texelFetch(lamps,ivec2(k%312,k/312),0);}
`+metal.common;
const quad=head+`
out vec2 coord;
void main(){coord=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(coord,1.,1.);}`;
const glow=head+`
layout(location=0) in vec4 from;
layout(location=1) in vec3 to;
layout(location=2) in vec4 color;
out vec2 uv;flat out vec4 c;
void main(){
 uv=vec2((gl_VertexID&1)==0?-1.:1.,gl_VertexID<2?-1.:1.);c=color;
 float width=from.w;
 if(c.w<.5){
    gl_Position=project3(from.xyz);
    gl_Position.xy+=uv*vec2(1./s.play.axis.w,1.)*s.play.eye.w*width;
    gl_Position.z-=.086*min(.9,width/max(.06,gl_Position.w));
    if(distance(from.xyz,s.tip.xyz)<.008)gl_Position.z=-.64*gl_Position.w;
 }else{
    vec3 U=normalize(cross(to-from.xyz,from.xyz-s.play.eye.xyz));
    gl_Position=project3((uv.y<0.?from.xyz:to)+U*(width*uv.x));
 }
}`;
export function programs(gl){
 function link(v,f){
   const p=gl.createProgram(),u={};
   for(const [type,src] of [[gl.VERTEX_SHADER,v],[gl.FRAGMENT_SHADER,f]]){
    const sh=gl.createShader(type);gl.shaderSource(sh,src);gl.compileShader(sh);
    gl.attachShader(p,sh);gl.deleteShader(sh);
   }
   gl.linkProgram(p);
   return ()=>{
    if(!gl.getProgramParameter(p,gl.LINK_STATUS)){
      for(const sh of gl.getAttachedShaders(p)){
       const log=gl.getShaderInfoLog(sh);
       if(log)console.error(log.split('\n').slice(0,20).map(a=>a+' '+gl.getShaderSource(sh).split('\n')[+a.split(':')[2]-1]).join('\n'));
      }
      throw Error('shader',{cause:gl.getProgramInfoLog(p)});
    }
    gl.useProgram(p);gl.uniformBlockBinding(p,gl.getUniformBlockIndex(p,'Frame'),0);
    for(let k of 'lo span model motion role bones count shadows reflectOn'.split(' '))u[k]=gl.getUniformLocation(p,k);
    for(let [k,n] of Object.entries({img:0,bumps:1,sky:2,lamps:3,reflected:4,film:5}))gl.uniform1i(gl.getUniformLocation(p,k),n);
    return {p,...u};
   }
 }
 const batch={
   world:link(vert,frag+metal.sky+metal.duel+'void main(){pixel=surface(ObjectIn(wp,wn,col,cls.x,cls.y,lp));}'),
   stag:link(deer,frag+metal.hart+'void main(){pixel=spirit(ObjectIn(wp,wn,col,cls.x,cls.y,lp));}'),
   glow:link(glow,head+`in vec2 uv;flat in vec4 c;out vec4 pixel;
     void main(){float n=dot(uv,uv);float f=c.w<.5?exp(-n*5.31)*.153+exp(-n*26.)*.29+exp(-n*119.)*.56:1.-smoothstep(.6,1.,abs(uv.x));pixel=vec4(c.rgb*f,0.);}`),
   sky:link(quad,head+'in vec2 coord;uniform sampler2D sky;out vec4 pixel;\n'+metal.common+metal.sky+`
    void main(){vec3 d=normalize(s.play.axis.xyz+(coord.x*s.play.axis.w*s.play.r.xyz+coord.y*s.play.u.xyz)/s.play.eye.w);if(s.info.w>.5)d.z=-d.z;pixel=vec4(night(d,s.info.y,sky),1.);}`),
   grade:link(quad,head+'uniform sampler2D film;out vec4 pixel;\n'+metal.common+metal.post)
 };
 return ()=>Object.fromEntries(Object.entries(batch).map(([k,f])=>[k,f()]));
}
