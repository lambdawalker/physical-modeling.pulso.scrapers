// SPDX-License-Identifier: MIT
import {mountWorkbench} from './instrument-workbench.js';
// Surco's existing MIDI phrase keys, controlled by the same native transport.
export function mountGrooves(root,{action,knob,clearKnobs}){
 let data=null,active=false,stamp='';
 const abort=new AbortController();
 function draw(){
  if(!data||!active)return;
  const next=JSON.stringify(data);if(next===stamp)return;stamp=next;clearKnobs();root.replaceChildren();
  const title=document.createElement('h3');title.textContent='Scrape grooves';root.append(title);
  const hint=document.createElement('p');hint.textContent='The phrase keys play the same editable execution profiles as the keyboard. Tempo below 40 follows the host.';root.append(hint);
  const controls=document.createElement('div');controls.className='panel-actions';
  data.grooves.forEach((name,i)=>{const b=document.createElement('button');b.textContent=name;b.setAttribute('aria-pressed',String(data.groove===i));b.addEventListener('click',()=>action(50,i),{signal:abort.signal});controls.append(b);});
  const stop=document.createElement('button');stop.textContent='Stop groove';stop.addEventListener('click',()=>action(51),{signal:abort.signal});controls.append(stop);root.append(controls,knob(String(data.tempo)));
 }
 return {update(next){if(next)data=next;draw();},setActive(value){active=value;root.hidden=!value;if(value)draw();},show(){draw();},dispose(){action(51);abort.abort();clearKnobs();root.replaceChildren();}};
}

export function mountSurcoWorkbench(root,options){
 const groove=document.createElement('div'),library=document.createElement('div');root.append(groove,library);
 const g=mountGrooves(groove,options),w=mountWorkbench(library,options,{product:'Surco',pages:['Library','MIDI'],actions:{learn:null},factoryKits:[{id:0,label:'Cuban',action:2},{id:1,label:'Boricua',action:2},{id:2,label:'Merengue',action:2},{id:5,label:'Resin',action:2},{id:7,label:'Fish',action:2},{id:9,label:'Reco',action:2}],libraryActions:[{id:36,label:'Edit execution profiles',action:20}]});
 let active=false,page='Grooves';
 const display=()=>{root.hidden=!active;g.setActive(active&&page==='Grooves');w.setActive(active&&page!=='Grooves');if(page==='Grooves')g.show();else w.show(page);};
 return {setActive(value){active=value;display();},show(name){page=name;display();},update(...args){g.update(...args);w.update(...args);},dispose(){g.dispose();w.dispose();root.replaceChildren();}};
}
