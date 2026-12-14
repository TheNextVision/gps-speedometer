const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {chromium}=require(process.env.PLAYWRIGHT_MODULE || 'playwright');
(async()=>{
 const browser=await chromium.launch({headless:true,channel:'msedge'});
 const context=await browser.newContext({viewport:{width:390,height:844},isMobile:true,hasTouch:true});
 const page=await context.newPage();
 const errors=[],sockets=[];
 page.on('pageerror',error=>errors.push(error.message));
 page.on('websocket',socket=>sockets.push(socket.url()));
 await page.goto(process.env.SIMULATOR_URL || 'http://127.0.0.1:8007/');
 await page.getByRole('status').filter({hasText:'Offline bereit'}).waitFor();
 await page.waitForTimeout(2500);
 await page.locator('#btn1').click();
 await page.waitForTimeout(500);
 assert.ok((await page.locator('#velocityListUl').textContent()).length>0);
 await page.getByRole('button',{name:'GPS-Ausfall simulieren',exact:true}).click();
 await page.waitForTimeout(1100);
 await context.setOffline(true);
 await page.reload();
 await page.getByRole('status').filter({hasText:'Offline bereit'}).waitFor();
 await page.getByRole('button',{name:'GPS-Signal einschalten',exact:true}).waitFor();
 await page.getByRole('button',{name:'GPS-Signal einschalten',exact:true}).click();
 await page.waitForTimeout(2500);
 assert.equal(await page.locator('#btn1').isEnabled(),true);
 assert.ok((await page.locator('#velocityListUl').textContent()).length>0);
 assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
 const cache=await page.evaluate(async()=>{const keys=await caches.keys();return (await caches.open(keys.find(k=>k.startsWith('gps-simulator-')))).keys().then(r=>r.length);});
 assert.equal(cache,9);
 assert.deepEqual(sockets,[]);
 assert.deepEqual(errors,[]);
 await context.setOffline(false);
 if(!process.env.SIMULATOR_URL){
  const workerPath=path.resolve('simulator-dist/sw.js');
  const original=fs.readFileSync(workerPath,'utf8');
  try {
   // A broken new release must not replace the complete installed release.
   fs.writeFileSync(workerPath,original.replace(/gps-simulator-[a-f0-9]+/g,'gps-simulator-broken-test').replace('const FILES = [','const FILES = ["./missing-test-file",'));
   await page.evaluate(async()=>{const r=await navigator.serviceWorker.getRegistration();await r.update();});
   await page.waitForTimeout(1800);
   await context.setOffline(true);
   await page.reload();
   await page.getByRole('status').filter({hasText:'Offline bereit'}).waitFor();
   await context.setOffline(false);
   // A complete new release activates without losing local demo state.
   fs.writeFileSync(workerPath,original.replace(/gps-simulator-[a-f0-9]+/g,'gps-simulator-update-test'));
   await page.evaluate(async()=>{const r=await navigator.serviceWorker.getRegistration();await r.update();});
   await page.waitForFunction(()=>navigator.serviceWorker.controller!==null);
   await page.waitForTimeout(1500);
   assert.equal(await page.evaluate(()=>localStorage.getItem('gps-speedometer-simulator-v1')!==null),true);
   await context.setOffline(true);
   await page.reload();
   await page.getByRole('status').filter({hasText:'Offline bereit'}).waitFor();
   await page.waitForFunction(()=>document.querySelector('#velocityListUl').textContent.length>0);
   console.log('PASS: failed update preserves offline release; complete update preserves demo data and works offline');
  } finally { fs.writeFileSync(workerPath,original); }
 }
 console.log('PASS: mobile layout, complete offline package, offline reload, persisted GPS settings/history, resumed simulation, zero real WebSockets, zero JS errors');
 await browser.close();
})().catch(error=>{console.error(error);process.exitCode=1;});
