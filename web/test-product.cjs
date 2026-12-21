// SPDX-License-Identifier: MIT
// Real browser, native Wasm editor, WAM audio and persisted profile state.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.css')?'text/css':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1000},hasTouch:true}),errors=[];page.on('pageerror',e=>errors.push(e.stack||e.message));
  await page.addInitScript(()=>{const Original=AudioWorkletNode;window.AudioWorkletNode=class extends Original{constructor(...args){super(...args);window.testNode=this;window.peak=0;const meter=args[0].createAnalyser();this.connect(meter);const data=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(data);window.peak=Math.max(window.peak,...data.map(Math.abs));},10);}};});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
  await page.locator('canvas').focus();await page.keyboard.press('q');await page.waitForFunction(()=>window.peak>1e-6);
  await page.selectOption('#view','html');await page.waitForFunction(()=>!document.querySelector('#view').disabled);await page.locator('.controls-panel .knob').first().waitFor();
  const baseline=await page.evaluate(()=>window.testNode.getParameterValues(false));
  const key=page.locator('.piano button[data-midi="36"]');await key.click({modifiers:['Control']});const dialog=page.getByRole('dialog',{name:'Execution profile'});await dialog.waitFor();
  assert.equal(await dialog.locator('fieldset').count(),5);assert.equal(await dialog.locator('.pressure-graph').count(),2);
  const pressureCurve=dialog.locator('.pressure-graph .envelope-line').nth(1),curveBefore=await pressureCurve.getAttribute('d');assert(curveBefore.length>100,'Native physical pressure samples must draw the graph');
  const pressure=dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true});await pressure.fill('73');await pressure.press('Enter');assert.notEqual(await pressureCurve.getAttribute('d'),curveBefore,'Draft pressure must update the native curve');
  await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();await page.waitForTimeout(100);
  assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline,'Draft audition must not write state');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline);
  await key.click({modifiers:['Control']});await dialog.waitFor();await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).fill('71');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).press('Enter');await dialog.getByRole('button',{name:'Save shared profile',exact:true}).click();
  const saved=await page.evaluate(()=>window.testNode.getParameterValues(false));assert.notDeepEqual(saved,baseline);
  await key.click({modifiers:['Control']});await dialog.waitFor();assert.equal(await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).inputValue(),'71');await dialog.getByRole('button',{name:'Copy for key',exact:true}).click();await dialog.getByRole('textbox',{name:'New profile name',exact:true}).fill('Browser scrape');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).fill('69');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).press('Enter');assert.equal(await dialog.getByRole('textbox',{name:'New profile name',exact:true}).inputValue(),'Browser scrape');await dialog.getByRole('button',{name:'Create profile',exact:true}).click();
  for(const tab of ['Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Library','MIDI','Grooves']){await page.locator('.instrument-tabs').getByRole('button',{name:tab,exact:true}).click();assert(await page.locator('.controls-scroll').innerText(),tab+' must render its native panel');}
  await page.locator('.instrument-tabs').getByRole('button',{name:'Inspect',exact:true}).click();const spectrumToggle=page.getByRole('button',{name:'Spectrum',exact:true});if(await spectrumToggle.getAttribute('aria-pressed')!=='true')await spectrumToggle.click();await key.click();await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum')?.dataset.level)>0,null,{timeout:10000});
  await page.locator('.instrument-tabs').getByRole('button',{name:'All',exact:true}).click();const search=page.getByRole('searchbox',{name:'Find a parameter'});await search.fill('pressure');await page.waitForTimeout(100);assert.equal(await page.locator('.controls-panel .knob[data-base="4"]').count(),0);await search.fill('');
  fs.mkdirSync('preview',{recursive:true});await page.screenshot({path:'preview/Surco-execution-desktop.png',fullPage:true});
  await page.setViewportSize({width:390,height:844});await page.waitForTimeout(250);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
  await key.scrollIntoViewIfNeeded();const bounds=await key.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:bounds.x+bounds.width/2,y:bounds.y+bounds.height/2}]});await page.waitForTimeout(650);await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await dialog.waitFor();assert(await dialog.locator('.profile-control-grid').count()>0);await page.screenshot({path:'preview/Surco-execution-mobile.png',fullPage:true});await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
  assert.deepEqual(errors,[]);console.log('Surco real browser profile transactions, graphs, panels, search and mobile passed');
 }finally{await browser.close();server.close();}
})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
