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
const names=['대연회장','현관 홀','대계단','움직이는 계단','회랑','동쪽 계단','도서관 금서 구역','서쪽 안뜰','호수 계단','검은 호숫가','호그와트 선착장','경기장 돌다리','퀴디치 경기장','호숫가 계단','퀴디치 경기장 상공','검은 호수 상공','호그와트 상공'];
const spells=[['행복한 기억','자동 공격 피해량 +0.51'],['무언 주문','주문 간격 17% 단축'],['제미니오','동시 공격 대상 +1'],['덤블도어의 군대','연쇄 공격 대상 +1'],['파이어볼트','이동 속도 ↑  ·  회피 대기 ↓'],['루핀의 초콜릿','정신력 최대 +24  ·  회복 +36'],['그리핀도르의 용기','수호 시간 +3초  ·  피해 +1'],['아씨오','수집 반경 +2.3 m']];
const lords=['검은 호수의 망령','금지된 숲의 추적자','아즈카반의 간수장','아즈카반의 군주'];
const attacks=['디멘터의 키스   ·   원 밖으로','서리의 창   ·   푸른 선 밖으로','절망의 고리   ·   중앙이나 바깥으로','심연의 십자   ·   대각선으로'];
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
function settings(){
 icon('sound',pref.mute?'mute':'audio');txt('quality',['자동 조절','고화질','균형','절전'][pref.quality]+'  ›');
 txt('sfx',pref.sfx?'켜짐':'꺼짐');txt('music',pref.music?'켜짐':'꺼짐');
 $('sensitivity').value=pref.sensitivity;
 txt('best',pref.best?'최장 생존  '+clock(pref.best):'');
 sound.apply();save();
}
function panels(){
 const title=g.mode===0,lost=g.mode===4;live=!dialog&&g.mode===1;
 screenBox.classList.toggle('playing',live);
 show('hud',!title&&!lost);show('cover',title);show('shade',dialog);show('map',atlas&&live);
 show('sound',title);show('fullscreen',!!document.fullscreenEnabled&&(title||!mobile));
 show('chart',live);icon('menu',title?'settings':'pause');
 if(!live){clearInput();release()}
 if(!dialog)return;
 txt('heading',lost?'수호의 끝':title?'게임 설정':'일시 정지');
 show('settingsBox',!lost);show('result',lost);show('home',!title);
 txt('result',lost?'생존 '+clock(g.time)+'　·　Lv. '+g.level+'　·　퇴치 '+g.kills+'마리':'');
 txt('resume',lost?'다시 도전':title?'확인':'계속하기');
 txt('help',mobile?'왼쪽 이동  ·  오른쪽 드래그로 시점 조절\n회피와 수호 주문을 누르고, 강화 카드를 탭하세요.\n빗자루 탑승 후 화살표를 길게 누르면 상승·하강합니다.':'WASD 이동  ·  마우스 시점  ·  Space 회피  ·  E 수호\nQ 계단 회전  ·  Tab 지도  ·  1~3 강화  ·  R 빗자루\n비행 중 Space 상승  ·  C 하강  ·  Q 회피  ·  F 전체 화면');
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
 lastMenu=key;txt('up','주문 강화  ·  '+g.pending+'회 남음');
 [...$('options').children].forEach((b,k)=>{
    const item=g.choices[k],skill=spells[item];
    b.firstElementChild.textContent=(mobile?'':(k+1)+'   ')+skill[0];
    b.lastElementChild.textContent=item===6?'은빛 사슴  '+game.e.ward_duration(g.skills[6])+'초 → '+game.e.ward_duration(g.skills[6]+1)+'초':skill[1];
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
 if(!g?.mode && e.target.closest?.('#mac a') && e.code==='Enter')return;
 if(!g?.mode && e.code==='Tab')return;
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
function hud(route){
 txt('level',g.level);txt('hp',Math.ceil(g.hp)+' / '+g.maxhp);txt('xp',g.xp+' / '+g.need);
 meter('.health',g.hp/g.maxhp);meter('.xp',g.xp/g.need);
 show('patron',g.nova>0);document.querySelector('.patron').hidden=g.nova<=0;
 if(g.nova>0){txt('patron','은빛 사슴   '+g.nova.toFixed(1)+'초');meter('.patron',g.nova/game.e.ward_duration(g.skills[6]))}
 txt('place',!g.flying&&Math.hypot(g.x+70.95,g.y-9.28)<4.3?'경기장 돌다리':g.zone===4?(g.x<0?'슬리데린 회랑':'래번클로 회랑'):g.zone===8&&Math.abs(g.x+91)<3.35?'돌다리':names[g.zone]);
 txt('wave',(g.flying?'비행   ·   '+Math.round(g.ground+19)+' m   ·   ':'')+'습격 '+g.wave+'차   ·   '+clock(g.time));
 txt('score','디멘터 '+g.kills+'마리 퇴치');
 const bosses=g.duel.filter(a=>a.boss>=0),bossKey=bosses.map(a=>a.phase+':'+a.boss).join();
 if(lastBoss!==bossKey||!bosses.length&&$('elites').childElementCount){
   $('elites').innerHTML=bosses.map(a=>'<div class="elite">'+lords[a.phase]+'<div class="bar"><i></i></div></div>').join('');lastBoss=bossKey;
 }
 let warn='';
 bosses.forEach((a,i)=>{
   const e=g.enemy[a.boss];
   $('elites').children[i].querySelector('i').style.transform='scaleX('+clamp(e.hp/e.limit)+')';
   if(a.windup>0&&(!warn||game.e.exposed(game.w,g.duel.indexOf(a))))warn=attacks[a.pattern]+'   '+a.windup.toFixed(1)+'초';
 });
 if(!bosses.length&&g.next_boss>g.time&&g.next_boss-g.time<5)warn='정예 디멘터 접근 중   '+Math.ceil(g.next_boss-g.time)+'초';
 if(g.perfect>.55)warn='완벽한 회피';
 txt('warning',warn);
 for(let [id,cd,k] of [['dodgeKey',g.dash,g.flying?'Q':'Space'],['call',g.shock,'E']]){
    const b=$(id);b.classList.toggle('busy',cd>.01);b.querySelector('strong').textContent=cd>.01?cd.toFixed(1):'';
    b.lastElementChild.textContent=(mobile?'':k+' · ')+(id==='call'?'패트로누스':'회피');
 }
 show('vertical',!!g.flying);
 const ride=game.broom();let hint='',btn='',key='';hintBtn=0;
 if(ride>0&&ride<4){btn=ride===3?'착륙':ride===2?'빗자루 부르기':'님부스 2000 탑승';key='R';hintBtn=8}
 else if(g.flying)hint=g.blocked>0?'빈 착륙 지점으로 이동하세요':ride===4?'낮게 내려가면 착륙할 수 있습니다':mobile?'화살표로 고도 조절':'Space 상승   ·   C 하강   ·   Q 회피';
 else if(g.zone===2||g.zone===3){btn=g.swing>0&&g.swing<1?'계단 회전 중':'계단 회전';key='Q';hintBtn=4}
 else if(route&&route.goal>=0)hint=route.wait>=0?'계단이 연결되길 기다리세요':'빛을 따라 빗자루로   ·   '+Math.ceil(route.metres)+' m';
 else if(g.zone===1&&Math.abs(g.y+35)<4)hint='서쪽 회랑을 지나면 안뜰이 나옵니다';
 else if(g.zone===11||g.zone===13)hint='Lv. 10에 퀴디치 경기장이 열립니다';
 else if(g.time<5)hint=mobile?'왼쪽 이동   ·   오른쪽 시점   ·   자동 공격':(!document.pointerLockElement?'화면을 클릭하거나 드래그해 시점을 조절하세요':'자동 공격   ·   E 은빛 사슴 소환');
 show('interact',!!btn&&!atlas);txt('interact',(mobile?'':key+'   ')+btn);
 txt('hint',atlas?'':hint);
 cards();
 if(g.time-lastMap>.067||lastMap<0){
    if(!mobile)map($('radar'),g,route,true);
    if(atlas){map($('atlas'),g,route);txt('legend',route?'황금빛 길   ·   빗자루까지 '+Math.ceil(route.metres)+' m':'흰색 화살표  나의 위치     붉은 점  디멘터     보라색 점  정예')}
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
 const route=g.level>=10&&!g.owns&&!g.flying?game.route():null;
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
 txt('mission','불러오기 실패 · '+(e?.message||'네트워크 상태를 확인하세요.').slice(0,74));ready=false;live=false;
}
cv.addEventListener('webglcontextlost',e=>{e.preventDefault();fail(Error('그래픽 메모리를 다시 불러오세요.'))});
settings();
try{
 [game,graphics]=await Promise.all([loadCore(),renderer(cv,mobile,n=>{
  document.querySelector('#line b').style.width=n+'%';txt('loading',(n<34?'마법 준비 중':n<79?'호그와트 불러오는 중':'성문을 여는 중')+'   '+n+'%');
 },pref.quality)]);
 g=game.g;panels();frame(performance.now());ready=true;
 show('load',false);show('start',true);
}catch(e){fail(e)}
