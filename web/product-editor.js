// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountSurcoWorkbench} from './product-grooves.js';
export default (plugin,root,options)=>mountInstrument(plugin,root,options,{
 product:'Surco',noun:'scraper',plural:'scrapers',surfaces:layout=>layout?.aim?.surfaces||[],defaultNote:36,
 tabs:['All','Play','Body','Execution','Grooves','Mix','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Library','MIDI'],
 workPages:['Grooves','Library','MIDI'],mountWorkbench:mountSurcoWorkbench,
 mountExecution:mountExecutionEditor,actions:{count:null,select:null,hands:null,focus:null}
});
