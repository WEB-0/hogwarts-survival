import {readFileSync as read,writeFileSync as write} from 'node:fs';
import {MeshoptSimplifier as S} from './build/node_modules/meshoptimizer/index.js';
await S.ready;
const blocks=[],stats={};
for(const name of ['actors','grounds','castle']){
 let file=read('build/'+name+'.bin'),off=4;
 for(let j=0;j<file.readUInt32LE(0);j++){
   const kind=file.readUInt32LE(off),nv=file.readUInt32LE(off+4),ni=file.readUInt32LE(off+8);
   const offset=off+file.byteOffset,span=new Float32Array(file.buffer,offset+24,3);
   const xyz=new Float32Array(nv*3),attrs=new Float32Array(nv*3);
   off+=36;
   for(let v=0;v<nv;v++){
     for(let i=0;i<3;i++){
       xyz[v*3+i]=file.readUInt16LE(off+i*2)/65535*span[i];
       attrs[v*3+i]=file.readInt8(off+8+i)/127;
     }
     off+=16;
   }
   let Type=nv>=65536?Uint32Array:Uint16Array;
   let orig=Uint32Array.from(new Type(file.buffer,file.byteOffset+off,ni));off+=(Type.BYTES_PER_ELEMENT*ni+3)&~3;
   const [rate,tol,wn]=({1:[.27,.064,.010],2:[.29,.146,.011],3:[.29,.15,.017],4:[.106,6.2,.046],5:[.29,.39,.023],6:[.4,.045,.009],10:[.25,1.32,.33],14:[.45,.025,.003],16:[.25,.016,.004]})[kind]||[1,0,0];
   let output=orig;
   if(ni>=480&&rate<1){
     const [tri]=S.simplifyWithAttributes(orig,xyz,3,attrs,3,[wn,wn,wn],null,Math.floor(ni*rate/3)*3,tol,['ErrorAbsolute','Permissive','Prune','RegularizeLight']);
     if(tri.length>0&&tri.length<ni*.88)output=tri;
   }
   let header=Buffer.alloc(4);blocks.push(header);
   if(output!==orig){
      header.writeUInt32LE(output.length);
      let buf=Buffer.from(Type.from(output).buffer);blocks.push(buf);if(buf.length%4)blocks.push(Buffer.alloc(2));
   }
   const s=stats[kind]??=[0,0];s[0]+=ni/3;s[1]+=output.length/3;
 }
 if(off!==file.length)throw Error(name);
}
console.log(stats);
write('build/detail.bin',Buffer.concat(blocks));
