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
  const slot=page.locator('.slot-strip .slot-card[data-slot]'),preset=page.locator('.drum-preset');assert.equal(await slot.count(),1,'Surco has one physical scraper');
  const initialPreset=await preset.inputValue(),nextPreset=await preset.locator('option').nth(1).getAttribute('value');
  assert.equal(await preset.locator('option').count(),18);
  for(const [id,voice] of [[nextPreset,0],['12',1],['17',6],[initialPreset,0]]){
    await preset.selectOption(id);
    await page.waitForFunction(()=>document.querySelector('.slot-strip .slot-card[data-slot]')?.getAttribute('aria-label').includes(document.querySelector('.drum-preset').selectedOptions[0].textContent));
    await page.waitForFunction(async expected=>(await window.testNode.getParameterValues(false))['4564']?.value===expected,voice);
  }
  assert((await slot.innerText()).includes('GOURD'),'The native scraper preset code is displayed');
  const baseline=await page.evaluate(()=>window.testNode.getParameterValues(false));
  const vibration=page.getByRole('button',{name:'Vibration',exact:true}),motion=await vibration.getAttribute('aria-pressed');assert(['true','false'].includes(motion));await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),String(motion!=='true'));await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),motion);assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline,'View toggles must not write sound parameters');
  const silence=async()=>{await page.evaluate(()=>{for(let c=0;c<16;c++)window.testNode.scheduleEvents({type:'wam-midi',time:0,data:{bytes:[0xb0|c,120,0]}});});await page.waitForTimeout(180);await page.evaluate(()=>window.peak=0);};
  const aim=page.getByRole('region',{name:'Audition surface'});await aim.waitFor();assert.equal(await aim.locator('[data-surface]').count(),1);assert.equal(await aim.locator('[data-surface]').textContent(),'S1');
  const outline=await aim.locator('.surface-outline').getAttribute('d');assert.equal(outline,'M0,0L0,300L300,300L300,0Z','The curved ridge uses its rectangular unwrapped chart');
  await aim.getByRole('spinbutton',{name:'Strike X',exact:true}).fill('42');await aim.getByRole('spinbutton',{name:'Strike X',exact:true}).press('Tab');
  await aim.getByRole('spinbutton',{name:'Strike Y',exact:true}).fill('93');await aim.getByRole('spinbutton',{name:'Strike Y',exact:true}).press('Tab');
  await aim.getByRole('button',{name:'Rectangle variation',exact:true}).click();await aim.getByRole('button',{name:'Show actual hitting surface',exact:true}).click();assert.equal(await aim.getByRole('button',{name:'Rectangle variation',exact:true}).getAttribute('aria-pressed'),'true');assert.equal(await aim.locator('.surface-outline').getAttribute('d'),outline);
  await aim.getByRole('button',{name:'Position variation',exact:true}).click();
  for(const [name,value]of [['X variation value','11'],['Y variation value','23'],['Area angle value','37']]){const input=aim.getByRole('spinbutton',{name,exact:true});await input.fill(value);await input.press('Enter');}
  await aim.getByRole('button',{name:'Close position variation',exact:true}).click();
  await page.locator('.piano-bar details summary').click();await page.locator('.piano-bar .velocity').fill('69');await page.locator('.piano-bar .velocity').press('Tab');await page.locator('.piano-bar details summary').click();
  await silence();await aim.getByRole('button',{name:'Audition',exact:true}).click();await page.waitForFunction(()=>window.peak>1e-6);assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline,'Main audition map must not write profiles or retired globals');
  const key=page.locator('.piano button[data-midi="36"]');await key.click({modifiers:['Control']});const dialog=page.getByRole('dialog',{name:'Execution profile'});await dialog.waitFor();
  assert.equal(await dialog.locator('fieldset').count(),5);assert.equal(await dialog.locator('.pressure-graph').count(),2);
  const pressureCurve=dialog.locator('.pressure-graph .envelope-line').nth(1),curveBefore=await pressureCurve.getAttribute('d');assert(curveBefore.length>100,'Native physical pressure samples must draw the graph');
  const pressure=dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true});await pressure.fill('73');await pressure.press('Enter');assert.notEqual(await pressureCurve.getAttribute('d'),curveBefore,'Draft pressure must update the native curve');
  const draftPad=dialog.locator('.execution-surface-pad');assert.equal(await draftPad.locator('.surface-outline').getAttribute('d'),outline);
  await draftPad.getByRole('button',{name:'Rectangle variation',exact:true}).click();await draftPad.getByRole('button',{name:'Show actual hitting surface',exact:true}).click();assert.equal(await draftPad.getByRole('button',{name:'Rectangle variation',exact:true}).getAttribute('aria-pressed'),'true');assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline);
  await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();const stage=page.locator('.stage-canvas canvas');await stage.scrollIntoViewIfNeeded();const stageBox=await stage.boundingBox();let sounded=false;
  for(const [x,y]of [[.5,.5],[.35,.5],[.65,.5],[.5,.35],[.5,.65]]){await silence();await page.mouse.click(stageBox.x+x*stageBox.width,stageBox.y+y*stageBox.height);await page.waitForTimeout(120);if(await page.evaluate(()=>window.peak>1e-6)){sounded=true;break;}}
  assert(sounded,'A visible 3D draft click must audition the current recipe');assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline);
  await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor();assert.equal(await pressure.inputValue(),'73');
  const draftXY=await draftPad.locator('.surface-values input').evaluateAll(inputs=>inputs.map(input=>input.value));
  await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();await stage.scrollIntoViewIfNeeded();const sceneBox=await stage.boundingBox();await silence();await page.mouse.click(sceneBox.x+sceneBox.width*.65,sceneBox.y+sceneBox.height*.5,{button:'right'});await page.waitForFunction(()=>window.peak>1e-6);
  const beforeCamera=await stage.screenshot();await page.mouse.move(sceneBox.x+sceneBox.width*.4,sceneBox.y+sceneBox.height*.5);await page.mouse.down({button:'middle'});await page.mouse.move(sceneBox.x+sceneBox.width*.5,sceneBox.y+sceneBox.height*.6,{steps:6});await page.mouse.up({button:'middle'});
  // Wait for the software renderer to present the new view on slow CI hosts.
  let orbited=false;
  for(let i=0;i<15&&!orbited;i++){
    await page.waitForTimeout(100);
    orbited=!beforeCamera.equals(await stage.screenshot());
  }
  assert(orbited,'Middle drag still orbits during draft editing');
  await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor();assert.deepEqual(await draftPad.locator('.surface-values input').evaluateAll(inputs=>inputs.map(input=>input.value)),draftXY,'Right audition and camera controls must preserve draft position');
  await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();await page.waitForTimeout(100);
  assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline,'Draft audition must not write state');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),baseline);
  await key.click({modifiers:['Control']});await dialog.waitFor();await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).fill('71');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).press('Enter');await dialog.getByRole('button',{name:'Save shared profile',exact:true}).click();
  const saved=await page.evaluate(()=>window.testNode.getParameterValues(false));assert.notDeepEqual(saved,baseline);
  await key.click({modifiers:['Control']});await dialog.waitFor();assert.equal(await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).inputValue(),'71');await dialog.getByRole('button',{name:'Copy for key',exact:true}).click();await dialog.getByRole('textbox',{name:'New profile name',exact:true}).fill('Browser scrape');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).fill('69');await dialog.getByRole('spinbutton',{name:'Contact pressure value',exact:true}).press('Enter');assert.equal(await dialog.getByRole('textbox',{name:'New profile name',exact:true}).inputValue(),'Browser scrape');await dialog.getByRole('button',{name:'Create profile',exact:true}).click();
  for(const tab of ['Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Library','MIDI','Grooves']){await page.locator('.instrument-tabs').getByRole('button',{name:tab,exact:true}).click();assert(await page.locator('.controls-scroll').innerText(),tab+' must render its native panel');}
  await page.locator('.instrument-tabs').getByRole('button',{name:'Inspect',exact:true}).click();const spectrumToggle=page.getByRole('button',{name:'Spectrum',exact:true});if(await spectrumToggle.getAttribute('aria-pressed')!=='true')await spectrumToggle.click();await key.click();await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum')?.dataset.level)>0,null,{timeout:10000});
  await page.locator('.instrument-tabs').getByRole('button',{name:'All',exact:true}).click();const search=page.getByRole('searchbox',{name:'Find a parameter'});await search.fill('pressure');await page.waitForTimeout(100);assert.equal(await page.locator('.controls-panel .knob[data-base="4"]').count(),0);await search.fill('');
  await page.getByRole('button',{name:'Reset camera',exact:true}).click();await page.waitForTimeout(150);
  fs.mkdirSync('preview',{recursive:true});await page.screenshot({path:'preview/Surco-execution-desktop.png',fullPage:true});
  await page.setViewportSize({width:390,height:844});await page.waitForTimeout(250);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
  await key.scrollIntoViewIfNeeded();const bounds=await key.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:bounds.x+bounds.width/2,y:bounds.y+bounds.height/2}]});await page.waitForTimeout(650);await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await dialog.waitFor();assert(await dialog.locator('.profile-control-grid').count()>0);await page.screenshot({path:'preview/Surco-execution-mobile.png',fullPage:true});await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
  assert.deepEqual(errors,[]);console.log('Surco actual surface maps, local audition, 3D draft audio, camera isolation, profile transactions, graphs, panels and mobile passed');
 }finally{await browser.close();server.close();}
})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
