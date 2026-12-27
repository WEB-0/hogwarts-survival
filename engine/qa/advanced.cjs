const {chromium}=require('../build/node_modules/playwright');
const assert=require('node:assert/strict');
const addr=process.env.BASE||'http://127.0.0.1:8743/';
const mob=process.argv[2]==='mob',name=mob?'touch':'desktop';
(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--no-first-run','--ignore-gpu-blocklist']});
 try{
 const p=await b.newPage({viewport:mob?{width:844,height:390}:{width:1600,height:900},hasTouch:mob,isMobile:mob,deviceScaleFactor:1});
 const errs=[];p.on('console',m=>{if(m.type()==='error')errs.push(m.text());console.log(m.text().slice(0,200))});
 p.on('pageerror',e=>{console.log(e);errs.push(e.message)});
 await p.route('**/game.js',async route=>{
   let resp=await route.fetch(),src=await resp.text();
   await route.fulfill({response:resp,body:src+'\nObject.assign(window,{game,graphics,g,pref,panels,sound});'});
 });
 await p.goto(addr);await p.waitForSelector('#start:visible',{timeout:20000});
 const snap=async id=>p.screenshot({path:'qa/'+name+'-'+id+'.png'});
 const wait=t=>p.waitForTimeout(t);
 const press=async id=>mob?p.tap(id):p.click(id);
 const state=async s=>console.log(s,await p.evaluate(()=>{let {frames,draws,tris,hdr,res,width,glError}=graphics.stats();return JSON.stringify({mode:g.mode,t:+g.time.toFixed(2),level:g.level,zone:g.zone,flying:g.flying,ground:+g.ground.toFixed(1),pending:g.pending,boss:g.duel.map(a=>[a.boss,a.phase]),frames,draws,tris,width,glError})}));
 await state('title');await press('#start');await wait(430);await state('start');
 await p.evaluate(()=>{g.xp=g.need});
 await wait(390);await snap('cards');let before=await p.evaluate(()=>g.time);await wait(230);
 assert(await p.evaluate(b=>g.time>b+.1&&g.pending>0,before));
 if(mob)await press('#options button:first-child');else await p.keyboard.press('Digit1');
 assert(await p.evaluate(()=>g.pending===0));
 await p.evaluate(()=>{g.level=9;g.xp=g.need;g.imm=30;});
 await wait(650);await state('pair');
 assert(await p.evaluate(()=>g.level===10&&g.duel.every(a=>a.boss>=0)&&game.route().count>1));
 if(mob){await press('#options button:nth-child(2)');await press('#chart')}else{await p.keyboard.press('Digit2');await p.keyboard.press('Tab')}
 await wait(210);await snap('atlas');await state('atlas');
 if(mob)await press('#closeMap');else await p.keyboard.press('Tab');
 await p.evaluate(()=>{g.x=-46;g.y=-51;g.ground=0;g.yaw=0;g.pitch=-.12;g.vx=0;g.vy=0});
 await wait(400);await snap('path');await state('path');
 await p.evaluate(()=>{g.x=-70.95;g.y=6.38;g.yaw=0;g.pitch=-.05});
 await wait(380);await state('broom');await snap('broom');
 assert.equal(await p.evaluate(()=>game.broom()),1);
 if(mob)await press('#interact');else await p.keyboard.press('r');
 await wait(300);
 assert.equal(await p.evaluate(()=>g.flying),1);
 const z=await p.evaluate(()=>g.ground);
 if(mob){
   const m=await p.context().newCDPSession(p);
   const rect=await p.locator('[data-btn="16"]').boundingBox();
   await m.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:rect.x+14,y:rect.y+13,id:1}]});
   await wait(1300);await m.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});
 }else{await p.keyboard.down('Space');await wait(1300);await p.keyboard.up('Space')}
 await state('fly');assert(await p.evaluate(z=>g.ground>z+1,z));
 await p.evaluate(()=>{g.pitch=-.28;g.yaw=0;g.level=19;g.xp=g.need;g.imm=16});
 await wait(400);await snap('lord');await state('lord');
 assert(await p.evaluate(()=>g.level===20&&g.duel[0].phase===3&&g.enemy[g.duel[0].boss].kind===4));
 if(mob)await press('#options button:last-child');else await p.keyboard.press('Digit3');
 await p.evaluate(()=>{g.pitch=-.33;g.yaw=0;g.ground=43});
 await wait(600);await snap('pitch');
 await p.evaluate(()=>{g.x=-199;g.y=-28;g.yaw=1.65;g.pitch=-.18;g.ground=38});
 if(mob)await press('#call');else await p.keyboard.press('e');
 await wait(710);await snap('air');await state('air');
 await p.evaluate(()=>{g.imm=0;g.hp=-5});
 await wait(260);await snap('lost');await state('lost');assert.equal(await p.evaluate(()=>g.mode),4);
 await press('#resume');await wait(200);assert(await p.evaluate(()=>g.mode===1&&g.level===1&&!g.owns));
 if(mob){await p.setViewportSize({width:390,height:844});await wait(280);await snap('portrait');await press('#call');await wait(300);assert(await p.evaluate(()=>g.nova>0))}
 console.log('errors',errs);assert(!errs.length);
 }finally{await b.close()}
})()
