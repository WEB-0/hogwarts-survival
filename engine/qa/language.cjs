// Run from the repository root with the game served on localhost.
const {chromium,webkit}=require('../build/node_modules/playwright');
const assert=require('node:assert/strict');
const path=require('node:path');
const touch=process.argv.includes('touch');
const live=process.argv.includes('live');
const site=live?'https://web-0.github.io/hogwarts-survival/':process.env.BASE||'http://127.0.0.1:8743/';
const repo='https://github.com/WEB-0/hogwarts-survival';

async function check(){
 const browser=touch?await webkit.launch():await chromium.launch({channel:'chrome'});
 try{
  const page=await browser.newPage({viewport:touch?{width:844,height:390}:{width:1366,height:768},isMobile:touch,hasTouch:touch});
  page.setDefaultTimeout(60000);
  const failures=[];
  page.on('pageerror',e=>{failures.push(e.message);console.error(e.message)});
  page.on('console',m=>{if(m.type()==='error')console.error(m.text().slice(0,260))});
  const click=selector=>touch?page.tap(selector):page.click(selector);
  const wait=async selector=>{
   await page.waitForSelector(selector+':visible, #retry:visible');
   if(await page.isVisible('#retry'))throw Error(await page.innerText('#mission'));
  };
  const text=selector=>page.innerText(selector);
  const shot=async name=>{
   if(!process.env.SHOTS)return;
   await page.waitForTimeout(250);
   await page.screenshot({type:'jpeg',quality:89,path:path.join(process.env.SHOTS,(touch?'mobile-':'desktop-')+name+'.jpg')});
  };
  const checkEnglish=async()=>{
   const strings=await page.evaluate(()=>document.body.innerText.replaceAll('한국어',''));
   assert.doesNotMatch(strings,/[가-힣]/);
  };
  await page.goto(site);
  await wait('#start');
  assert.equal(await text('#language'),'English');
  assert.equal(await text('#start'),'탐험 시작');
  await shot('ko');
  assert.equal(await page.getAttribute('#github','href'),repo);
  assert.equal(await page.getAttribute('#github','target'),'_blank');
  // Confirm the actual click destination without downloading GitHub in the test.
  await page.context().route(repo,route=>route.fulfill({status:200,body:'Repository'}));
  const [tab]=await Promise.all([page.waitForEvent('popup'),click('#github')]);
  await tab.waitForURL(repo);await tab.close();await page.bringToFront();
  await page.context().unroute(repo);
  if(touch)await click('#language');
  else{await page.focus('#language');await page.keyboard.press('Enter')}
  assert.equal(await text('h1'),'Hogwarts Survival');
  assert.equal(await text('#start'),'Start Exploring');
  assert.equal(await text('#language'),'한국어');
  await checkEnglish();await shot('en');
  if(!live){
   for(const [width,height] of (touch?[[568,320],[667,375],[390,844],[1024,768]]:[[1024,768],[1280,720]])){
    await page.setViewportSize({width,height});await page.waitForTimeout(250);
    const issues=await page.evaluate(()=>{
     const $=s=>document.querySelector(s);
     const at=s=>$(s).getBoundingClientRect();
     const visible=['#github','#language','#start','#macNote','#download','#hints','h1'];
     const failed=visible.filter(s=>{
      const b=at(s);
      return b.left<0||b.top<0||b.right>innerWidth+1||b.bottom>innerHeight+1;
     });
     if(innerWidth>innerHeight&&at('#intro').bottom>at('#hints').top)failed.push('overlap');
     return failed;
    });
    assert.deepEqual(issues,[]);
    await shot('en'+width);
   }
   await page.setViewportSize(touch?{width:844,height:390}:{width:1366,height:768});
  }
  await page.reload();await wait('#start');assert.equal(await page.title(),'Hogwarts Survival');
  await click('#start');await wait('#hud');
  await page.waitForFunction(()=>document.querySelector('#place').textContent==='Great Hall');
  assert.equal(await text('#place'),'Great Hall');
  assert.equal(await page.isVisible('#github'),false);
  if(touch)await click('#call');else await page.keyboard.press('e');
  await wait('#patron');await checkEnglish();await shot('play');
  if(touch)await click('#chart');else await page.keyboard.press('Tab');
  await wait('#map');
  assert.match(await text('#paper h2'),/Marauder/);
  await checkEnglish();await shot('map');
  if(touch)await click('#closeMap');else await page.keyboard.press('Tab');
  if(touch)await click('#menu');else await page.keyboard.press('p');
  await wait('#dialog');
  await checkEnglish();await shot('pause');
  assert.equal(await text('#heading'),'Paused');
  await click('#dialogLang');assert.equal(await text('#heading'),'일시 정지');
  await click('#resume');await page.waitForSelector('#dialog',{state:'hidden'});
  await page.waitForFunction(()=>document.querySelector('#place').textContent==='대연회장');
  assert.equal(await text('#place'),'대연회장');
  await page.goto(site+'?lang=en');await wait('#start');
  assert.equal(await text('h1'),'Hogwarts Survival');
  await click('#language');assert.equal(await page.title(),'호그와트 서바이벌');
  assert.equal(new URL(page.url()).searchParams.get('lang'),'ko');
  assert.deepEqual(failures,[]);
  console.log('PASS',site,touch?'WebKit touch':'Chrome desktop');
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1});
