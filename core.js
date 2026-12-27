// Shared native World layout. No per-frame JSON or copying back to the core.
export async function binary(path){
  const r=await fetch(path);
  if(!r.ok)throw Error(path+' '+r.status);
  if(!path.endsWith('.bin'))return r.arrayBuffer();
  // itch.io may set Content-Encoding automatically for our gzip blocks.
  // The browser then returns raw bytes. Inspect the data, not the file name.
  const payload=await r.arrayBuffer(),head=new Uint8Array(payload,0,2);
  if(head[0]!==31||head[1]!==139)return payload;
  if(globalThis.DecompressionStream){
    const input=new Response(payload).body;
    if(input)return new Response(input.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
  }
  const result=(await import('./unzip.js')).gunzipSync(new Uint8Array(payload));
  return result.byteLength===result.buffer.byteLength?result.buffer:result.slice().buffer;
}
export async function loadCore(){
 const [{instance:{exports:e}},roof]=await Promise.all([binary('core.wasm').then(a=>WebAssembly.instantiate(a)),binary('roof.bin')]);
 const ptr=e.allocate_words(roof.byteLength/4);
 new Uint8Array(e.memory.buffer,ptr,roof.byteLength).set(new Uint8Array(roof));
 e.install_roofs(ptr,1280,1152);e.free_words(ptr,roof.byteLength/4);
 const w=e.new_world(),r=e.allocate_words(196);
 let mem,i,f,offset=w/4;
 function views(){if(mem!==e.memory.buffer){mem=e.memory.buffer;i=new Int32Array(mem);f=new Float32Array(mem)}}
 function fields(desc,obj={}){
  for(let field of desc.split(' ')){
   const at=offset++,n=field.startsWith(':');if(n)field=field.slice(1);
   Object.defineProperty(obj,field,{get(){views();return (n?i:f)[at]},set(v){views();(n?i:f)[at]=v}})
  }
  return obj;
 }
 function list(length,desc){return Array.from({length},()=>fields(desc))}
 function ints(n){const start=offset;offset+=n;return new Proxy([],{get(_,k){views();return k=='length'?n:i[start+Number(k)]}})}
 const g=fields(':mode :kills :level :wave :xp :need :pending :sounds');
 g.choices=ints(3);g.skills=ints(8);
 fields('time yaw pitch hp maxhp imm cast cool spawn dash dodge shock nova walk hurt notice heal x y vx vy dx dy cx cy :rng :spi :ri ground swing hold pulse_z :layer :stair :dest :zone :encounters next_boss',g);
 g.duel=list(2,':boss :phase :pattern :sequence delay windup x y z radius ax ay span duration impact');
 fields('chill :rank :flying :owns vz takeoff bank blocked unlock drain sx sy perfect saved :dodged',g);
 g.stag=fields('x y z ax ay dx dy age scale pitch cx cy side reach burst');
 const shade='x y vx vy z hp limit phase age hit floor tx ty next_z steer :kind ward fear fx fy';
 g.dead=list(10,shade);g.enemy=list(84,shade);
 g.drops=list(256,'x y vx vy :worth z age');g.sparks=list(520,'x y vx vy z vz ttl start :kind');g.rays=list(32,'x y tx ty h1 h2 life phase');
 if(offset*4-w!==e.core_size())throw Error('World ABI');
 offset=r/4;const path=fields(':count :goal metres :wait');path.points=list(64,'x y :via');
 const reset=title=>e.core_reset(w,crypto.getRandomValues(new Uint32Array(1))[0],+title);
 reset(true);
 return {g,w,reset,e,step:(x,y,b)=>e.step_game(w,1/120,x,y,b),choose:k=>e.take_skill(w,k),broom:()=>e.broom_status(w),route(){e.guide_route(w,r);return path}};
}
