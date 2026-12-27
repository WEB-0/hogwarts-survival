const {chromium,webkit}=require('../build/node_modules/playwright');
const assert=require('node:assert');
const addr=process.env.BASE||'http://127.0.0.1:8743/';
const label=process.argv[2]||'pc',mob=label!=='pc',web=label==='webkit';
const width=mob?844:1440,height=mob?390:810;
(async()=>{
 const b=await (web?webkit:chromium).launch(web?{headless:true}:{channel:'chrome',headless:true,args:['--no-first-run','--ignore-gpu-blocklist']});
 try{
 const p=await b.newPage({viewport:{width,height},hasTouch:mob,isMobile:mob,deviceScaleFactor:1});
 const errs=[];p.on('console',m=>{if(m.type()==='error')errs.push(m.text());console.log(m.text().slice(0,220))});
 p.on('pageerror',e=>{console.log(e);errs.push(e.message)});
 await p.route('**/game.js',async route=>{
   let resp=await route.fetch(),src=await resp.text();
   await route.fulfill({response:resp,body:src+'\nwindow.test={game,graphics,g,pref,panels,get live(){return live},get atlas(){return atlas},get dialog(){return dialog}};'});
 });
 await p.goto(addr);await p.waitForSelector('#start:visible',{timeout:30000});
 const snap=async id=>p.screenshot({path:'qa/'+label+'-'+id+'.png'});
 const wait=t=>p.waitForTimeout(t);
 const state=async()=>p.evaluate(()=>{let {g,graphics,live,atlas}=test;return [g.mode,live,atlas,g.time,g.level,g.x,g.y,g.yaw,g.nova,g.pending,g.hp,graphics.stats()]});
 const press=async id=>mob?p.tap('#'+id):p.click('#'+id);
 await wait(390);await snap('title');await press('start');await wait(320);await snap('start');console.log('start',await state());
 if(mob&&!web){
   const s=await p.context().newCDPSession(p);let fire=(type,pts)=>s.send('Input.dispatchTouchEvent',{type,touchPoints:pts.map(([id,x,y])=>({id,x,y}))});
   await fire('touchStart',[[1,124,275],[2,603,182]]);
   await fire('touchMove',[[1,124,221],[2,670,190]]);await wait(350);
   await fire('touchEnd',[]);await press('call');
 }else{
    await p.keyboard.down('w');await wait(435);await p.keyboard.up('w');await p.keyboard.press('e');
 }
 await wait(900);await snap('combat');console.log('combat',await state());
 if(mob)await press('chart');else await p.keyboard.press('Tab');
 await wait(700);console.log('map',await state());await snap('map');
 if(mob)await press('closeMap');else await p.keyboard.press('Tab');
 if(mob)await press('menu');else await p.keyboard.press('p');
 await wait(300);await snap('pause');console.log('pause',await state());
 await press('resume');await wait(330);console.log('back',await state());
 console.log('errors',errs);assert(!errs.length);
 }finally{await b.close()}
})()
