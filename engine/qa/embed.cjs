// Test the extracted archive in a sandboxed frame on a second origin, never the source tree.
const {chromium,webkit}=require('../build/node_modules/playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve('build/check/game/files');
const names=fs.readdirSync(root),seen=new Set(),errors=[];
const media={'.html':'text/html; charset=utf-8','.css':'text/css','.js':'text/javascript','.wasm':'application/wasm','.png':'image/png','.woff2':'font/woff2','.mp3':'audio/mpeg','.webp':'image/webp','.bin':'application/octet-stream'};
const serve=f=>new Promise(res=>{let server=http.createServer(f);server.listen(0,'127.0.0.1',()=>res(server))});
const url=s=>'http://127.0.0.1:'+s.address().port;
const engine=process.argv[2]||'chrome',tmp='qa/zip-'+engine+'-';
const precompressed=engine!=='plain';
const touch=engine==='webkit'||engine==='touch';
(async()=>{
 const cdn=await serve((r,s)=>{
   const prefix='/game/files/',name=r.url.slice(prefix.length);
   if(!r.url.startsWith(prefix)||!names.includes(name)){
    errors.push(r.url);s.writeHead(404).end();return
   }
   seen.add(name);const file=path.join(root,name),ext=path.extname(file);
   const headers={'Content-Type':media[ext]||'text/plain','X-Content-Type-Options':'nosniff','Content-Length':fs.statSync(file).size};
   if(precompressed&&ext==='.bin')headers['Content-Encoding']='gzip';
   s.writeHead(200,headers);fs.createReadStream(file).pipe(s);
 });
 const host=await serve((r,s)=>{
   s.writeHead(200,{'Content-Type':'text/html'}).end('<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><link rel="icon" href="data:,"><style>*{margin:0;border:0}iframe{width:100vw;height:100vh;display:block}</style><iframe allow="fullscreen;autoplay" sandbox="allow-scripts allow-same-origin allow-pointer-lock" src="'+url(cdn)+'/game/files/index.html"></iframe>');
 });
 let b;
 try{
   b=engine==='webkit'?await webkit.launch():await chromium.launch({channel:'chrome',headless:true});
   const p=await b.newPage({viewport:touch?{width:844,height:390}:{width:1600,height:900},isMobile:touch,hasTouch:touch,deviceScaleFactor:touch?2:1});
   if(engine==='plain')await p.addInitScript(()=>{delete window.DecompressionStream});
   p.on('pageerror',e=>{console.error(e);errors.push(e.message)});
   p.on('console',m=>{if(m.type()==='error'){console.error(m.text().slice(0,260));errors.push(m.text())}});
   p.on('request',r=>{if(!r.url().startsWith(url(cdn))&&!r.url().startsWith(url(host)))errors.push('external '+r.url())});
   await p.goto(url(host));
   const frame=p.frames().find(f=>f.url().startsWith(url(cdn)));
   const click=sel=>touch?frame.tap(sel):frame.click(sel);
   const wait=n=>p.waitForTimeout(n),snap=n=>p.screenshot({path:tmp+n+'.png'});
   await frame.waitForSelector('#start:visible',{timeout:20000});
   await wait(350);await snap('title');
   await click('#start');await frame.waitForSelector('#hud:visible');await wait(600);
   assert.equal(await frame.locator('#place').innerText(),'대연회장');
   if(touch)await click('#call');else await p.keyboard.press('e');
   await wait(815);await snap('play');
   assert(await frame.locator('#patron').isVisible());
   if(touch)await click('#chart');else await p.keyboard.press('Tab');
   await frame.waitForSelector('#map:visible');
   const previous=await frame.innerText('#wave');
   await wait(1210);assert.notEqual(await frame.innerText('#wave'),previous);
   if(touch)await click('#closeMap');else await p.keyboard.press('Tab');
   await frame.waitForSelector('#map',{state:'hidden'});
   if(touch)await click('#menu');else await p.keyboard.press('p');
   await frame.waitForSelector('#dialog:visible');
   await click('#quality');await click('#resume');await wait(520);
   assert.equal(await frame.locator('#dialog').isVisible(),false);
   const pixels=await frame.evaluate(()=>{
     let c=document.getElementById('view');return {width:c.width,height:c.height,error:c.getContext('webgl2').getError()};
   });
   assert(!pixels.error);
   const unvisited=names.filter(f=>!seen.has(f)&&!f.endsWith('.txt')&&f!=='hat.png'&&f!=='unzip.js');
   console.log(engine,precompressed?'CDN gzip':'raw gzip fallback',pixels,'requests',seen.size,'unvisited',unvisited,'errors',errors.length);
   assert.equal(errors.length,0);assert.equal(unvisited.length,0);
   if(engine==='plain')assert(seen.has('unzip.js'));
 }finally{
   await b?.close();for(let s of [host,cdn]){s.close();s.closeAllConnections()}
 }
})()
