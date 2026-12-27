import {binary} from './core.js';
import {clamp} from './scene.js';
export function soundboard(pref){
 let ctx,master,amb,music,lake,last=-1,step=-1,clips=[];
 let cues=binary('cues.bin').catch(()=>null);
 function play(id,gain=.71,loop=false,pan=0){
   if(!ctx||!clips[id])return;
   const node=ctx.createBufferSource(),amp=ctx.createGain();amp.gain.value=gain;
   node.buffer=clips[id];node.loop=loop;node.connect(amp);
   if(pan&&ctx.createStereoPanner){
     const p=ctx.createStereoPanner();amp.connect(p);p.pan.value=pan;p.connect(master);
   }else amp.connect(master);
   node.start();return amp.gain;
 }
 function adjust(gain,n){gain?.setTargetAtTime(n,ctx.currentTime,.22)}
 function apply(){
   if(!ctx)return;
   adjust(master.gain,pref.mute?0:.9);
   adjust(music,pref.music?.87:0);
   adjust(amb,pref.sfx&&last>=0?.57*(1-.9*last):0);
   adjust(lake,pref.sfx&&last>=0?.46*last:0);
 }
 async function unlock(){
   if(ctx){if(ctx.state!=='running')ctx.resume().catch(()=>{});return}
   if(!window.AudioContext)return;
   ctx=new AudioContext();master=ctx.createGain();master.connect(ctx.destination);master.gain.value=pref.mute?0:.9;
   ctx.resume().catch(()=>{});
   async function song(path,id){
     try{clips[id]=await ctx.decodeAudioData(await binary(path+'.mp3'));
       if(id==12)music=play(12,0,true);if(id==13)lake=play(13,0,true);apply()
     }catch{}
   }
   song('Nocturne',12);song('lake',13);song('drain',14);
   const bytes=await cues;if(!bytes)return;
   let off=0;
   for(let j=0;j<=11;j++){
     const length=new DataView(bytes,off,4).getUint32(0,true);off+=4;
     const pcm=new Int16Array(bytes,off,length);off+=length*2;
     const b=ctx.createBuffer(1,length,24000),data=b.getChannelData(0);
     for(let k=0;k<length;k++)data[k]=pcm[k]/32768;clips[j]=b;
   }
   amb=play(10,0,true);apply();
 }
 function update(g){
   const flags=g.sounds;g.sounds=0;
   if(!ctx)return;
   const f=g.mode==1?.59*clamp((-g.x-23)/18)+.41*clamp((-g.x-71)/57):-1;
   if(Math.abs(last-f)>.006){last=f;apply()}
   if(pref.mute||!pref.sfx)return;
   for(let k=0;k<10;k++)if(flags&(1<<k))play(k,k===0?.55:.7);
   if(flags&2048)play(14,.74);
   let b=g.stag,i=g.nova>0&&b.age>2.75?Math.floor((b.age-2.75)*1.696):-1;
   if(i>=0&&i!==step&&b.burst>=2.66)play(11,.238*clamp(g.nova*1.6)*clamp(b.scale*1.3)/(1+.033*b.reach),false,clamp(.81*((b.x-g.x)*Math.cos(g.yaw)-(b.y-g.y)*Math.sin(g.yaw))/Math.max(.1,b.reach),-.81,.81));
   step=i;
 }
 return {apply,unlock,update,hide:()=>ctx?.suspend().catch(()=>{})};
}
