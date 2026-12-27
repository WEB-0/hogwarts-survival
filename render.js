import {binary} from './core.js';
import {programs} from './pipeline.js';
import {camera,actors,add,dot,sub,scale,mat,rot,Z,clamp,smooth} from './scene.js';
const {abs,min,max,round,hypot,sin}=Math;
export async function renderer(canvas,mobile,progress,quality=0){
 const gl=canvas.getContext('webgl2',{alpha:false,antialias:false,depth:false,stencil:false,powerPreference:'high-performance'});
 if(!gl)throw Error('WebGL 2를 지원하는 브라우저에서 열어주세요.');
 const hdr=!!gl.getExtension('EXT_color_buffer_float')||!!gl.getExtension('EXT_color_buffer_half_float');
 const ext=gl.getExtension('EXT_texture_filter_anisotropic');
 const get=programs(gl),T=gl.TEXTURE_2D,A=gl.TEXTURE_2D_ARRAY,B=gl.ARRAY_BUFFER,I=gl.ELEMENT_ARRAY_BUFFER,F=gl.FRAMEBUFFER;
 let detail;const packed=[],chunks=[],models={},light=[],fx=new Float32Array(110000);
 const tex=(i,p,target=T)=>{gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(target,p)};
 function bind(target,data,usage=gl.STATIC_DRAW){
  const b=gl.createBuffer();gl.bindBuffer(target,b);gl.bufferData(target,data,usage);return b;
 }
 function attr(i,n,type,sz,off,norm=false,div=0){
  gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,n,type,norm,sz,off);gl.vertexAttribDivisor(i,div);
 }
 const vao=()=>{const a=gl.createVertexArray();gl.bindVertexArray(a);return a};
 function mesh(data){
  let i=4;const n=new Uint32Array(data,0,1)[0];
  for(let j=0;j<n;j++){
   const [kind,v,count]=new Uint32Array(data,i,3);
   const lo=Array.from(new Float32Array(data,i+12,3)),span=Array.from(new Float32Array(data,i+24,3));
   const half=scale(span,.5),center=add(lo,half);i+=36;
   const a=vao();
   const source=bind(B,new Uint8Array(data,i,16*v));i+=16*v;
   attr(0,3,gl.UNSIGNED_SHORT,16,0,true);attr(1,2,gl.UNSIGNED_BYTE,16,6);
   attr(2,3,gl.BYTE,16,8,true);attr(3,4,gl.UNSIGNED_BYTE,16,11,true);
   const bytes=v<65536?2:4,type=bytes==2?gl.UNSIGNED_SHORT:gl.UNSIGNED_INT;
   bind(I,new Uint8Array(data,i,count*bytes));i+=((count*bytes+3)&~3);
   const chunk={a,kind,count,lo,span,half,center,type,source};packed.push(chunk);
   if(kind>=10&&kind<15)models[kind]=chunk;else chunks.push(chunk);
  }
  if(i!==data.byteLength)throw Error('모델 데이터 오류');
 }
 let deer,poses;
 function bones(data){
   const [v,count]=new Uint32Array(data,0,2);deer={a:vao(),count};
   bind(B,new Uint8Array(data,8,v*64));for(let j=0;j<4;j++)attr(j,4,gl.FLOAT,64,16*j);
   bind(I,new Uint8Array(data,8+v*64,count*4));poses=new Float32Array(data,8+v*64+count*4).slice();
 }
 function lamps(data){
   const [n,m]=new Uint32Array(data,0,2);let i=8;
   for(let j=0;j<n+m;j++){const l=j<n?4:3;light.push(Array.from(new Float32Array(data,i,l)));i+=4*l}
   tex(3,gl.createTexture());gl.texImage2D(T,0,gl.RGBA32F,312,840,0,gl.RGBA,gl.FLOAT,new Float32Array(data,i));
   gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(T,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
 }
 const buf=bind(gl.UNIFORM_BUFFER,160,gl.DYNAMIC_DRAW);gl.bindBufferBase(gl.UNIFORM_BUFFER,0,buf);
 const sprites=vao(),stream=bind(B,fx.byteLength,gl.DYNAMIC_DRAW);
 attr(0,4,gl.FLOAT,44,0,false,1);attr(1,3,gl.FLOAT,44,16,false,1);attr(2,4,gl.FLOAT,44,28,false,1);
 let done=0;
 const tick=n=>progress(done+=n);
 const image=async name=>{const i=new Image();i.src=name+'.webp';await i.decode();return i};
 gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL,gl.NONE);
 const compact=mobile&&quality!==1&&(navigator.deviceMemory||4)<=4;
 async function maps(key,id,side,layers){
    const size=compact&&side>512?512:side;
    tex(id,gl.createTexture(),A);
    gl.texStorage3D(A,1+Math.log2(size),gl.RGBA8,size,size,layers);
    if(ext&&!compact)gl.texParameterf(A,ext.TEXTURE_MAX_ANISOTROPY_EXT,2);
    const canvas=document.createElement('canvas');canvas.width=canvas.height=size;
    for(let j=0;j<layers;j++){
     let img=await image(key+j);
     if(side!==size){
       const ctx=canvas.getContext('2d');ctx.clearRect(0,0,size,size);ctx.drawImage(img,0,0,size,size);img=canvas;
     }
     gl.activeTexture(gl.TEXTURE0+id);
     gl.texSubImage3D(A,0,0,0,j,size,size,1,gl.RGBA,gl.UNSIGNED_BYTE,img);tick(1);
    }
    gl.generateMipmap(A);
 }
 async function sky(){
   let sky=await image('night');
   if(gl.getParameter(gl.MAX_TEXTURE_SIZE)<4096||compact){
     let d=document.createElement('canvas');d.width=2048;d.height=512;d.getContext('2d').drawImage(sky,0,0,2048,512);sky=d;
   }
   tex(2,gl.createTexture());gl.texImage2D(T,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,sky);
   gl.texParameteri(T,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);gl.generateMipmap(T);tick(4);
 }
 const stage=async(path,fn,n)=>{fn(await binary(path+'.bin'));tick(n)};
 await Promise.all([maps('base',0,1024,12),maps('bump',1,512,10),sky(),stage('actors',mesh,7),stage('detail',d=>detail=d,5),stage('lamps',lamps,3),stage('hart',bones,5),
    (async()=>{await stage('grounds',mesh,31);await stage('castle',mesh,22)})()]);
 let cursor=0;
 // Detail indices share the original position, colour and normal buffer.
 const section=m=>m.kind>=10?0:(m.kind===4||m.kind===5?2:1);
 for(const m of packed.sort((a,b)=>section(a)-section(b))){
   let n=new Uint32Array(detail,cursor,1)[0];cursor+=4;
   if(!n)continue;
   m.lite=vao();m.liteCount=n;
   gl.bindBuffer(B,m.source);
   attr(0,3,gl.UNSIGNED_SHORT,16,0,true);attr(1,2,gl.UNSIGNED_BYTE,16,6);
   attr(2,3,gl.BYTE,16,8,true);attr(3,4,gl.UNSIGNED_BYTE,16,11,true);
   const size=n*(m.type===gl.UNSIGNED_SHORT?2:4);
   bind(I,new Uint8Array(detail,cursor,size));cursor+=(size+3)&~3;
 }
 if(cursor!==detail.byteLength)throw Error('원거리 모델 형식 오류');
 detail=null;
 const pipe=get();
 const black=gl.createTexture();tex(4,black);gl.texImage2D(T,0,gl.RGBA,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array(4));gl.generateMipmap(T);
 function make(w,h,half){
   const color=gl.createTexture(),depth=gl.createRenderbuffer(),f=gl.createFramebuffer();
   tex(6,color);gl.texStorage2D(T,1+Math.floor(Math.log2(max(w,h))),half?gl.RGBA16F:gl.RGBA8,w,h);
   gl.texParameteri(T,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(T,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
   gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
   gl.bindRenderbuffer(gl.RENDERBUFFER,depth);gl.renderbufferStorage(gl.RENDERBUFFER,gl.DEPTH_COMPONENT24,w,h);
   gl.bindFramebuffer(F,f);gl.framebufferTexture2D(F,gl.COLOR_ATTACHMENT0,T,color,0);
   gl.framebufferRenderbuffer(F,gl.DEPTH_ATTACHMENT,gl.RENDERBUFFER,depth);
   const dispose=()=>{gl.deleteTexture(color);gl.deleteRenderbuffer(depth);gl.deleteFramebuffer(f)};
   if(gl.checkFramebufferStatus(F)!==gl.FRAMEBUFFER_COMPLETE){
      dispose();if(half)return make(w,h,false);throw Error('그래픽 메모리가 부족합니다.');
   }
   return {color,f,w,h,dispose};
 }
 let film,mirror,res=mobile?.86:1,lastMode=-1;
 const pose=new Float32Array(288);
 function resize(w,h,mode){
   const factor=mode===1?1:mode===2?.81:mode===3?.68:res;
   const cap=mode===1?(mobile?2073600:3686400):mode===3?640000:mobile?1340000:2304000;
   let k=min(devicePixelRatio||1,Math.sqrt(cap/w/h),gl.getParameter(gl.MAX_TEXTURE_SIZE)/max(w,h))*factor;
   const W=max(16,round(w*k)),H=max(16,round(h*k));
   if(film&&W===film.w&&H===film.h&&lastMode===mode)return;
   lastMode=mode;canvas.width=W;canvas.height=H;
   film?.dispose();mirror?.dispose();
   film=make(W,H,hdr);const q=mode==1?.56:mode==2||mode==3?.025:.39;
   mirror=make(max(1,round(W*q)),max(1,round(H*q)),hdr);
 }
 let frames=0,draws=0,tris=0;
 function render(game,t,w,h,mode,route){
   const g=game.g,low=mode==3||(mode==0&&res<.74);
   resize(w,h,mode);
   const c=camera(g,t,w/h),{eye,fw,up,rt,focus,ar,frame,floor}=c;
   const {list,shadows,count}=actors(game,c,fx,light,route,low);
   const [x,y,z]=eye;
   const gate=x< -25.5||(abs(y+35)<4.5&&fw[0]<.21)||(abs(y+64)<4&&z<6&&fw[0]<.21)||g.flying;
   const inside=!g.flying&&y<16&&(x> -74||(fw[0]>.12&&x> -110));
   const field=gate&&(g.flying||y> -28||fw[1]>-.27);
   const show=[false,inside,gate,field,gate,gate&&(g.flying||(x< -28.23&&fw[0]>-.92)),inside];
   show[15]=field&&(g.level<10||g.level===10&&g.unlock>4.5);show[16]=field&&!g.owns;
   const adaptive=mobile&&mode===0;
   const reflecting=!low&&mode!==2&&(!adaptive||res>.88)&&(z-floor>0)&&(fw[2]<.47)&&(x> -65||x< -108||g.flying);
   const prog=pipe.world;
   draws=tris=0;
   function draw(m,role=0,model,motion,simple=false){
     gl.uniform3fv(prog.lo,m.lo);gl.uniform3fv(prog.span,m.span);gl.uniform1i(prog.role,role);
     if(model)gl.uniformMatrix4fv(prog.model,false,model);
     if(motion)gl.uniform4fv(prog.motion,motion);
     const detail=simple&&m.lite,n=detail?m.liteCount:m.count;
     gl.bindVertexArray(detail||m.a);gl.drawElements(gl.TRIANGLES,n,m.type,0);
     draws++;tris+=n/3;
   }
   const pass=(target,reflection)=>{
     gl.bindFramebuffer(F,target.f);gl.viewport(0,0,target.w,target.h);
     frame[3]=+reflection;frame[4]=frame[6]=target.w;frame[5]=frame[7]=target.h;
     gl.bindBuffer(gl.UNIFORM_BUFFER,buf);gl.bufferSubData(gl.UNIFORM_BUFFER,0,frame);
     gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.depthMask(true);
     gl.clear(gl.DEPTH_BUFFER_BIT);
     gl.useProgram(pipe.sky.p);gl.bindVertexArray(null);gl.drawArrays(gl.TRIANGLES,0,3);
     tex(4,!reflection&&reflecting?mirror.color:black);
     gl.useProgram(prog.p);gl.uniform1i(prog.count,shadows.length/4);gl.uniform1i(prog.reflectOn,+(!reflection&&reflecting));
     if(shadows.length)gl.uniform4fv(prog.shadows,shadows);
     const planes=[fw,add(fw,rt,focus/ar),add(fw,rt,-focus/ar),add(fw,up,focus),add(fw,up,-focus)];
     const visible=[];
     cell:for(let o of chunks){
        if(!show[o.kind])continue;
        let [dx,dy,dz]=sub(o.center,eye);
        if(reflection)dz=2*floor-o.center[2]-z;
        if(o.kind!==6)for(const p of planes){
           if(dx*p[0]+dy*p[1]+dz*p[2]+o.half[0]*abs(p[0])+o.half[1]*abs(p[1])+o.half[2]*abs(p[2])<-.7)continue cell;
        }
        o.d=dx*dx+dy*dy+dz*dz;
        if(o.kind>=15&&o.d>46*46)continue;
        visible.push(o);
     }
     visible.sort((a,b)=>a.d-b.d);
     for(let o of visible){
       if(o.kind>=15){
         const zz=o.kind===16?.051*sin(t*2.11):g.level>=10?5.25*clamp((6-g.unlock)/1.5)**2:0;
         draw(o,3,mat([0,0,zz],rot(0),rot(Math.PI/2),Z));
       }else{
         const range=o.kind===4?0:o.kind===5?42:o.kind===1||o.kind===6?22:33;
         const far=o.d>range*range;
         const simplify=low||(reflection&&mode!==1)||(mode!==1&&(far||((mode===2||adaptive)&&o.d>140)));
         draw(o,0,null,null,simplify);
       }
     }
     if(!reflection){
       for(let a of list)draw(models[a.lod],2,a.mdl,a.motion);
       if(!c.title){
         if(g.flying)draw(models[14],3,c.broom);
         draw(models[10],1,c.glove,null,low||adaptive||mode===2);
       }
       if(g.nova>0&&g.stag.scale>.003){
          const st=pipe.stag,b=g.stag,age=b.age;
          const pos=age<2.08?age*96/2.08:96+((age-2.08)*1.696%1)*32;
          const n=Math.floor(pos),idx=((b.side<0?0:129)+n)*288;
          for(let i=0;i<288;i++)pose[i]=poses[idx+i]+(poses[idx+i+288]-poses[idx+i])*(pos-n);
          gl.useProgram(st.p);gl.uniformMatrix4fv(st.model,false,c.deer);gl.uniformMatrix4fv(st.bones,false,pose);
          gl.bindVertexArray(deer.a);gl.colorMask(false,false,false,false);
          // Guard the translucent colour pass against depth rounding on tiled GPUs.
          gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(0,4);
          gl.drawElements(gl.TRIANGLES,deer.count,gl.UNSIGNED_INT,0);
          gl.disable(gl.POLYGON_OFFSET_FILL);gl.colorMask(true,true,true,true);gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
          gl.drawElements(gl.TRIANGLES,deer.count,gl.UNSIGNED_INT,0);
       }
       gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);
       gl.useProgram(pipe.glow.p);gl.bindVertexArray(sprites);gl.bindBuffer(B,stream);
       gl.bufferSubData(B,0,fx,0,count*11);gl.drawArraysInstanced(gl.TRIANGLE_STRIP,0,4,count);
       gl.disable(gl.BLEND);gl.depthMask(true);
     }
     gl.bindFramebuffer(F,null);gl.bindVertexArray(null);tex(reflection?4:5,target.color);gl.generateMipmap(T);
   };
   if(reflecting)pass(mirror,true);pass(film,false);
   gl.disable(gl.DEPTH_TEST);gl.useProgram(pipe.grade.p);gl.drawArrays(gl.TRIANGLES,0,3);
   frames++;
 }
 return {render,adapt(fps){let k=res;if(fps<(mobile?27:39))k=max(.56,res-.12);else if(fps>(mobile?48:57))k=min(1,res+.06);res=k},
 stats(){return {frames,draws,tris,hdr,res,width:film?.w,height:film?.h,glError:gl.getError()}}};
}
