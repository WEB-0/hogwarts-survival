import {locales} from './i18n.js';
import {loadCore} from './core.js';
import {renderer} from './render.js';
import {soundboard} from './audio.js';
import {map} from './map.js';
import {clamp} from './scene.js';
const $=q=>document.getElementById(q),show=(q,visible)=>$(q).hidden=!visible;
const txt=(q,s)=>{if($(q).textContent!==s)$(q).textContent=s};
const icon=(q,id)=>$(q).querySelector('use').setAttribute('href','#'+id);
const screenBox=$('screen'),cv=$('view');
const pref={quality:0,sensitivity:100,mute:false,music:true,sfx:true,best:0};
try{Object.assign(pref,JSON.parse(localStorage.getItem('castle.4.3')))}catch{}
function save(){try{localStorage.setItem('castle.4.3',JSON.stringify(pref))}catch{}}
const clock=t=>[Math.floor(t/60),Math.floor(t%60)].map(i=>String(i).padStart(2,'0')).join(':');
const requested=new URLSearchParams(location.search).get('lang');
const validLanguage=lang=>lang==='en'||lang==='ko';
let lang=validLanguage(requested)?requested:validLanguage(pref.lang)?pref.lang:'ko';
let t=locales[lang], progress=null, failure=null;
const sound=soundboard(pref);
let mobile=matchMedia('(pointer:coarse)').matches||navigator.maxTouchPoints>1;
let rotated=false,w,h,game,g,graphics,ready=false,atlas=false,dialog=false,live=false,stopped=false;
let last=0,acc=0,titleTime=0,stamp=0,tally=0,resetAt=0,lastMap=-1;
let lastMenu='',lastBoss='',hintBtn=0,queued=0;
const keys=new Set(),pointers=new Map();
let joy=null,look=null,moveX=0,moveY=0;
function resize(){
 rotated=innerHeight>innerWidth*1.05;
 w=rotated?innerHeight:innerWidth;h=rotated?innerWidth:innerHeight;
 screenBox.style.width=w+'px';screenBox.style.height=h+'px';
 screenBox.classList.toggle('rot',rotated);screenBox.classList.toggle('touch',mobile);
 lastMap=-1;
}
resize();addEventListener('resize',resize);
function pos(e){return rotated?[e.clientY,h-e.clientX]:[e.clientX,e.clientY]}
function aim(dx,dy,rate){
 g.yaw+=dx*rate*pref.sensitivity*.01;g.pitch=clamp(g.pitch-dy*rate*pref.sensitivity*.01,-1.08,1.07);
}
function toggleFull(){
 try{if(document.fullscreenElement)document.exitFullscreen()?.catch(()=>{});
 else document.documentElement.requestFullscreen?.({navigationUI:'hide'})?.catch(()=>{})}catch{}
}
function lock(){
 if(!mobile&&!document.pointerLockElement&&live){
   try{cv.requestPointerLock?.()?.catch(()=>{})}catch{}
 }
}
function release(){if(document.pointerLockElement)document.exitPointerLock()}
function clearInput(){
 keys.clear();pointers.clear();queued=0;look=joy=null;moveX=moveY=0;
 $('stick').style.cssText='';$('stick').firstElementChild.style.transform='';
}
function showProgress(){
 const phase=progress===null?2:progress<34?0:progress<79?1:2;
 txt('loading',t.loading[phase]+(progress===null?'':'   '+progress+'%'));
}
function translate(){
 t=locales[lang];
 document.documentElement.lang=lang;
 document.title=t.title;
 for(const el of document.querySelectorAll('[data-text]'))el.textContent=t[el.dataset.text];
 for(const el of document.querySelectorAll('[data-aria]'))el.setAttribute('aria-label',t[el.dataset.aria]);
 for(const el of document.querySelectorAll('[data-text="switchTo"]'))el.lang=lang==='ko'?'en':'ko';
 lastBoss=lastMenu='';lastMap=-1;
 if(failure)txt('mission',t.errors[failure]);
 showProgress();
 settings();
 if(ready){
   panels();
   if(g.mode===3)hud(broomRoute());
 }
}
function switchLanguage(){
 lang=lang==='ko'?'en':'ko';
 pref.lang=lang;
 // A shared ?lang=en link should not undo a manual switch on reload.
 if(validLanguage(requested)){
   const url=new URL(location.href);url.searchParams.set('lang',lang);
   try{history.replaceState(history.state,'',url)}catch{}
 }
 translate();
}
$('language').onclick=$('dialogLang').onclick=switchLanguage;
function settings(){
 icon('sound',pref.mute?'mute':'audio');txt('quality',t.qualities[pref.quality]+'  ›');
 txt('sfx',pref.sfx?t.on:t.off);txt('music',pref.music?t.on:t.off);
 $('sensitivity').value=pref.sensitivity;
 txt('best',pref.best?t.best+'  '+clock(pref.best):'');
 sound.apply();save();
}
function panels(){
 const title=g.mode===0,lost=g.mode===4;live=!dialog&&g.mode===1;
 screenBox.classList.toggle('playing',live);
 $('cover').inert=dialog;$('hud').inert=dialog;document.querySelector('nav').inert=dialog;
 show('hud',!title&&!lost);show('cover',title);show('shade',dialog);show('map',atlas&&live);
 show('language',title);show('github',title);show('sound',title);show('fullscreen',!!document.fullscreenEnabled&&(title||!mobile));
 show('chart',live);icon('menu',title?'settings':'pause');
 if(!live){clearInput();release()}
 if(!dialog)return;
 txt('heading',lost?t.lost:title?t.settings:t.paused);
 show('settingsBox',!lost);show('result',lost);show('home',!title);
 txt('result',lost?t.result(clock(g.time),g.level,g.kills):'');
 txt('resume',lost?t.again:title?t.done:t.resume);
 txt('help',mobile?t.touchHelp:t.help);
}
function start(title=false){
 sound.unlock();clearInput();game.reset(title);atlas=dialog=false;lastMenu=lastBoss='';lastMap=-1;
 acc=0;last=0;resetAt=performance.now();stamp=0;tally=0;panels();settings();
 if(!title){window.focus();lock()}
}
function menu(){
 if(!ready)return;
 if(g.mode===4){start();return}
 dialog=!dialog;if(g.mode)g.mode=dialog?3:1;
 atlas=false;panels();last=0;stamp=0;
 if(!dialog){sound.unlock();lock()}
}
function chart(){
 if(!live)return;atlas=!atlas;show('map',atlas);lastMap=-1;
}
function choose(k){
 if(!live||!g.pending)return;
 game.choose(k);lastMenu='';cards();if(!g.pending&&!atlas)lock();
}
for(let i=0;i<3;i++){
 const b=document.createElement('button');b.innerHTML='<b></b><small></small>';
 b.onclick=()=>choose(i);$('options').append(b);
}
function cards(){
 show('cards',g.pending>0);if(!g.pending){lastMenu='';return}
 const key=[g.pending,g.level,g.choices[0],g.choices[1],g.choices[2],mobile].join();
 if(key===lastMenu)return;
 lastMenu=key;txt('up',t.upgrade(g.pending));
 [...$('options').children].forEach((b,k)=>{
    const item=g.choices[k],skill=t.spells[item];
    b.firstElementChild.textContent=(mobile?'':(k+1)+'   ')+skill[0];
    b.lastElementChild.textContent=item===6?t.stag+'  '+game.e.ward_duration(g.skills[6])+t.sec+' → '+game.e.ward_duration(g.skills[6]+1)+t.sec:skill[1];
 });
}
$('start').onclick=()=>start();$('home').onclick=()=>start(true);$('resume').onclick=$('menu').onclick=menu;
$('chart').onclick=$('mini').onclick=$('closeMap').onclick=chart;
$('map').onclick=e=>{if(e.target===$('map'))chart()};
$('fullscreen').onclick=toggleFull;$('retry').onclick=()=>location.reload();
$('sound').onclick=()=>{pref.mute=!pref.mute;settings();sound.unlock()};
$('quality').onclick=()=>{pref.quality=(pref.quality+1)%4;settings()};
for(let id of ['music','sfx'])$(id).onclick=()=>{pref.mute=false;pref[id]=!pref[id];settings();sound.unlock()};
$('sensitivity').oninput=e=>{pref.sensitivity=Number(e.target.value);save()};
$('interact').onclick=()=>{queued|=hintBtn};
window.addEventListener('keydown',e=>{
 if((!g?.mode||dialog)&&e.code==='Tab')return;
 if((!g?.mode||dialog)&&e.target.closest?.('a,button,input')&&['Enter','Space','ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.code))return;
 if(!ready||e.altKey||e.metaKey||e.ctrlKey)return;
 const k=e.code;
 if(!['KeyW','KeyA','KeyS','KeyD','ArrowUp','ArrowDown','ArrowLeft','ArrowRight','Enter','Space','Tab','Escape','KeyP','KeyM','KeyN','KeyF','KeyR','KeyC','KeyQ','KeyE','Digit1','Digit2','Digit3'].includes(k))return;
 e.preventDefault();if(e.repeat)return;
 if(k==='KeyF')return toggleFull();
 if(k==='KeyM')return $('sound').click();
 if(k==='KeyN')return $('music').click();
 if(k==='Escape'||k==='KeyP'){
   if(atlas)return chart();
   if((g.mode&&!dialog)||g.mode===3||(!g.mode&&dialog))menu();
   return;
 }
 if(k==='Enter'){if(dialog)menu();else if(!g.mode)start();else lock();return}
 if(!live)return;keys.add(k);
 if(k==='Tab')chart();
 if(k.startsWith('Digit'))choose(+k.slice(-1)-1);
 if(k==='Space'&&!g.flying)queued|=1;
 if(k==='KeyQ')queued|=g.flying?1:4;
 if(k==='KeyR')queued|=8;
 if(k==='KeyE')queued|=2;
});
addEventListener('keyup',e=>keys.delete(e.code));
addEventListener('contextmenu',e=>e.preventDefault());
document.addEventListener('pointerdown',e=>{
 if(!ready)return;
 if(e.pointerType==='touch'&&!mobile){mobile=true;resize();panels()}
 if(!live)return;
 const button=e.target.closest('[data-btn]');
 if(button){
   const b=+button.dataset.btn;queued|=b;pointers.set(e.pointerId,b);button.setPointerCapture(e.pointerId);return;
 }
 if(e.target!==cv)return;
 sound.unlock();e.preventDefault();
 if(e.pointerType==='mouse'&&!mobile){
    if(!document.pointerLockElement){lock();look={id:e.pointerId,start:pos(e)};cv.setPointerCapture(e.pointerId)}
    else queued|=e.button==2?2:1;
    return;
 }
 cv.setPointerCapture(e.pointerId);
 const [x,y]=pos(e);
 if(x<w*.43&&joy==null){
   joy={id:e.pointerId,x,y};$('stick').style.cssText='left:'+x+'px;top:'+y+'px;bottom:auto;transform:translate(-50%,-50%)';
 }else if(!look)look={id:e.pointerId,start:[x,y]};
});
document.addEventListener('mousemove',e=>{
 if(!live||!document.pointerLockElement)return;
 aim(rotated?e.movementY:e.movementX,rotated?-e.movementX:e.movementY,.00265);
});
document.addEventListener('pointermove',e=>{
 if(!live||document.pointerLockElement)return;
 let [x,y]=pos(e);
 if(e.pointerId===joy?.id){
    const r=$('stick').offsetWidth*.37,dx=x-joy.x,dy=y-joy.y,len=Math.max(Math.hypot(dx,dy),r);
    moveX=dx/len;moveY=-dy/len;
    $('stick').firstElementChild.style.transform='translate('+moveX*r+'px,'+(-moveY*r)+'px)';
 }else if(e.pointerId===look?.id){aim(x-look.start[0],y-look.start[1],2.65/Math.max(300,h));look.start=[x,y]}
});
function up(e){
 pointers.delete(e.pointerId);
 if(e.pointerId===joy?.id){joy=null;moveX=moveY=0;$('stick').style.cssText='';$('stick').firstElementChild.style.transform=''}
 if(e.pointerId===look?.id)look=null;
}
for(let name of ['pointerup','pointercancel','lostpointercapture'])document.addEventListener(name,up);
document.addEventListener('pointerlockchange',()=>{
 if(!document.pointerLockElement&&live&&!mobile&&performance.now()-resetAt>400)menu()
});
function focusLost(){if(live)menu();clearInput()}
window.addEventListener('blur',focusLost);
document.addEventListener('visibilitychange',()=>{if(document.hidden){focusLost();sound.hide()}else last=0});
function step(dt){
 let x=moveX+keys.has('KeyD')-keys.has('KeyA'),y=moveY+keys.has('KeyW')-keys.has('KeyS');
 aim(keys.has('ArrowRight')-keys.has('ArrowLeft'),keys.has('ArrowDown')-keys.has('ArrowUp'),dt*1.83);
 let hold=0;
 if(g.flying){if(keys.has('Space'))hold|=16;if(keys.has('KeyC'))hold|=32}
 for(let b of pointers.values())hold|=(b&48);
 acc+=dt;
 while(acc>=1/120){
   game.step(x,y,hold|queued);queued=0;acc-=1/120;
   if(g.mode===4){
     pref.best=Math.max(pref.best,Math.floor(g.time));settings();dialog=true;atlas=false;panels();break;
   }
 }
}
function meter(sel,value){document.querySelector(sel+' i').style.transform='scaleX('+clamp(value)+')'}
function broomRoute(){return g.level>=10&&!g.owns&&!g.flying?game.route():null}
function hud(route){
 txt('level',g.level);txt('hp',Math.ceil(g.hp)+' / '+g.maxhp);txt('xp',g.xp+' / '+g.need);
 meter('.health',g.hp/g.maxhp);meter('.xp',g.xp/g.need);
 show('patron',g.nova>0);document.querySelector('.patron').hidden=g.nova<=0;
 if(g.nova>0){txt('patron',t.stag+'   '+g.nova.toFixed(1)+t.sec);meter('.patron',g.nova/game.e.ward_duration(g.skills[6]))}
 txt('place',!g.flying&&Math.hypot(g.x+70.95,g.y-9.28)<4.3?t.zones[11]:g.zone===4?(g.x<0?t.west:t.east):g.zone===8&&Math.abs(g.x+91)<3.35?t.stone:t.zones[g.zone]);
 txt('wave',(g.flying?t.flight+'   ·   '+Math.round(g.ground+19)+' m   ·   ':'')+t.wave(g.wave)+'   ·   '+clock(g.time));
 txt('score',t.score(g.kills));
 const bosses=g.duel.filter(a=>a.boss>=0),bossKey=bosses.map(a=>a.phase+':'+a.boss).join();
 if(lastBoss!==bossKey||!bosses.length&&$('elites').childElementCount){
   $('elites').innerHTML=bosses.map(a=>'<div class="elite">'+t.lords[a.phase]+'<div class="bar"><i></i></div></div>').join('');lastBoss=bossKey;
 }
 let warn='';
 bosses.forEach((a,i)=>{
   const e=g.enemy[a.boss];
   $('elites').children[i].querySelector('i').style.transform='scaleX('+clamp(e.hp/e.limit)+')';
   if(a.windup>0&&(!warn||game.e.exposed(game.w,g.duel.indexOf(a))))warn=t.attacks[a.pattern]+'   '+a.windup.toFixed(1)+t.sec;
 });
 if(!bosses.length&&g.next_boss>g.time&&g.next_boss-g.time<5)warn=t.incoming+'   '+Math.ceil(g.next_boss-g.time)+t.sec;
 if(g.perfect>.55)warn=t.perfect;
 txt('warning',warn);
 for(let [id,cd,k] of [['dodgeKey',g.dash,g.flying?'Q':'Space'],['call',g.shock,'E']]){
    const b=$(id);b.classList.toggle('busy',cd>.01);b.querySelector('strong').textContent=cd>.01?cd.toFixed(1):'';
    b.lastElementChild.textContent=(mobile?'':k+' · ')+(id==='call'?t.patronus:t.dodge);
 }
 show('vertical',!!g.flying);
 const ride=game.broom();let hint='',btn='',key='';hintBtn=0;
 if(ride>0&&ride<4){btn=t.ride[ride];key='R';hintBtn=8}
 else if(g.flying)hint=g.blocked>0?t.blocked:ride===4?t.lower:mobile?t.altitude:t.flyKeys;
 else if(g.zone===2||g.zone===3){btn=g.swing>0&&g.swing<1?t.turning:t.rotate;key='Q';hintBtn=4}
 else if(route&&route.goal>=0)hint=route.wait>=0?t.wait:t.follow+'   ·   '+Math.ceil(route.metres)+' m';
 else if(g.zone===1&&Math.abs(g.y+35)<4)hint=t.courtyard;
 else if(g.zone===11||g.zone===13)hint=t.locked;
 else if(g.time<5)hint=mobile?t.touch:(!document.pointerLockElement?t.aim:t.auto);
 show('interact',!!btn&&!atlas);txt('interact',(mobile?'':key+'   ')+btn);
 txt('hint',atlas?'':hint);
 cards();
 if(g.time-lastMap>.067||lastMap<0){
    if(!mobile)map($('radar'),g,route,t,true);
    if(atlas){map($('atlas'),g,route,t);txt('legend',route?t.trail(Math.ceil(route.metres)):t.legend)}
    lastMap=g.time;
 }
}
function frame(now){
 if(stopped)return;
 if(document.hidden){last=0;requestAnimationFrame(frame);return}
 let dt=last?Math.min(.15,(now-last)/1000):0;
 if(!live&&last&&dt<(dialog?1/12:1/31)){requestAnimationFrame(frame);return}
 last=now;
 if(live)step(dt);else if(!dialog)titleTime+=dt;
 const route=broomRoute();
 if(g.mode&&g.mode!==4)hud(route);
 sound.update(g);graphics.render(game,g.mode?g.time:titleTime,w,h,pref.quality,route);
 if(live&&!pref.quality){
   if(!stamp){stamp=now;tally=0}
   tally++;
   if(now-stamp>1900){graphics.adapt(1000*tally/(now-stamp));stamp=now;tally=0}
 }
 requestAnimationFrame(frame);
}
function fail(e){
 stopped=true;sound.hide();console.error(e);show('start',false);show('cover',true);show('retry',true);show('load',false);show('shade',false);show('hud',false);
 failure=Object.hasOwn(t.errors,e?.message)?e.message:'network';
 ready=false;live=false;dialog=false;$('cover').inert=false;document.querySelector('nav').inert=false;
 show('github',true);show('language',true);show('chart',false);$('mission').classList.add('error');txt('mission',t.errors[failure]);
}
cv.addEventListener('webglcontextlost',e=>{e.preventDefault();fail(Error('context'))});
translate();
try{
 [game,graphics]=await Promise.all([loadCore(),renderer(cv,mobile,n=>{
  document.querySelector('#line b').style.width=n+'%';progress=n;showProgress();
 },pref.quality)]);
 g=game.g;panels();frame(performance.now());ready=true;
 show('load',false);show('start',true);
}catch(e){fail(e)}
