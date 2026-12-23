// SPDX-License-Identifier: MIT
// Product policy only. Panels, transactions and the responsive shell live in Common.
int browserVisiblePanel=0,browserGroove=-1;
bool browserFocus=false;
void browserWrite(int id,float value){
 if(id<0||id>=execution::parameterCount||!std::isfinite(value))return;
 if(id>=total&&id<execution::first)writeStudio(id,value);else write(id,value);
}
void browserLayout(bool catalog) override {
 auto& p=panel.studioPanel;auto mic=panel.micStrip();
 bool rebuild=catalog||!EM_ASM_INT({return !!Module.surcoCatalog;});
 pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1);
 pm::ui::browser::execution(panel.keyEditor,panel.book());
 panel.ensurePreview();pm::ui::browser::surface(panel.book().surface(0,0));
 if(rebuild){
  EM_ASM({Module.surcoCatalog=({groups:{Play:[],Body:[],Mix:[]},owners:{},categories:{},choices:{},profiles:[]});});
  for(int i:assignable){const char* category=i==Pitch||i==Tempo?"Play":i==Ridges?"Body":"Mix";EM_ASM({Module.surcoCatalog.groups[UTF8ToString($0)].push(String($1));Module.surcoCatalog.categories[$1]=([UTF8ToString($0)]);Module.surcoCatalog.owners[$1]=({slot:0});},category,i);}
  for(int i:{int(Model),int(Tool),int(Surface)}){
   EM_ASM({Module.surcoCatalog.groups.Body.push(String($0));Module.surcoCatalog.categories[$0]=(['Body','Construction']);Module.surcoCatalog.choices[$0]=([]);},i);
   for(int n=0;n<=int(specs[i].hi);n++)EM_ASM({Module.surcoCatalog.choices[$0].push(UTF8ToString($1));},i,option(i,n));
  }
  for(int i:order)EM_ASM({Module.surcoCatalog.profiles.push({id:$0,name:UTF8ToString($1)});},i,profiles[i].name);
  namespace fx=pm::dsp::studio;
  for(int f=0;f<fx::localCount;f++)EM_ASM({Module.surcoCatalog.owners[$0]=({slot:0,mic:UTF8ToString($1)});Module.surcoCatalog.categories[$0]=(['Microphones','Recording']);},p.local(mic,f),f<=fx::backA||f==fx::levelA||f==fx::muteA?"A":"B");
  for(int f=0;f<fx::microphone;f++)EM_ASM({Module.surcoCatalog.categories[$0]=(['FX','Strip','Recording']);},p.base+f);
  for(int f=0;f<fx::globalCount;f++)EM_ASM({Module.surcoCatalog.categories[$0]=(['Room','FX','Recording']);},p.global(f));
  for(int f=0;f<pm::model::fields;f++)if(p.options.exposes(f))EM_ASM({Module.surcoCatalog.categories[$0]=(['Model','Studio','Outputs']);},p.options.base+f);
 }
 constexpr const char* codes[]={"GOURD","GUIC","MER PRO","MER MID","MULTI F","RESIN S","RESIN T","FISH","RECO 3","RECO 4","GUAC","MULTI R","CLARO","LISO","VIVO","SOL","SEDA","METAL"};
 static_assert(std::size(codes)==std::size(profiles));
 EM_ASM({Module.surcoLayout=({slot:0,count:1,max:1,slots:[{name:UTF8ToString($10),code:UTF8ToString($12)}],profile:$0,profileNote:$1,catalog:Module.surcoCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,key:Module.pulsoExecution,camera:{yaw:$2,pitch:$3,zoom:$4,x:$5,y:$6,focus:!!$7,vibration:!!$11,hands:false},work:{groove:$8,tempo:$9,grooves:[]}});},panel.values[Model],noteFor(std::min(panel.chosen,strokes-1)),panel.pose.yaw,panel.pose.pitch,panel.pose.zoom,panel.pose.pan.x,panel.pose.pan.y,browserFocus,browserGroove,Tempo,profiles[int(panel.values[Model])].name,panel.pose.motion,codes[int(panel.values[Model])]);
 const auto& q=panel.previewRecipe;
 EM_ASM({Module.surcoLayout.aim=({x:$0,y:$1,velocity:$2,face:1,spreadX:$3,spreadY:$4,rotation:$5,variationShape:$6,surfaces:[Object.assign({id:1,label:'Ridged strip'},Module.pulsoSurface)]});},q[execution::X],q[execution::Y],panel.previewVelocity,q[execution::XVar],q[execution::YVar],q[execution::Rotation],q[execution::Shape]);
 for(const char* name:grooves)EM_ASM({Module.surcoLayout.work.grooves.push(UTF8ToString($0));},name);
 EM_ASM({Module.onLayout(Module.surcoLayout);});
}
void browserAction(int action,float value,float other) override {
 if(!std::isfinite(value)||!std::isfinite(other))return;
 auto writer=[&](int i,float v){browserWrite(i,v);};
 if(pm::ui::browser::executionAction(panel.keyEditor,panel.book(),action,value,other,writer)){flushAudition();panel.dirty=true;repaint();return;}
 if(pm::ui::browser::recordingAction(panel.studioPanel,panel.micStrip(),action,value,writer)){panel.dirty=true;repaint();return;}
 switch(action){
 case 0:case 1:break; // One physical scraper; Body/Scraper are recording buses.
 case 2:panel.selectBody(int(value),[this](int i,float v){write(i,v);});break;
 case 3:{int old=int(std::find(std::begin(order),std::end(order),int(panel.values[Model]))-std::begin(order));panel.selectBody(order[(old+(value<0?int(std::size(order))-1:1))%int(std::size(order))],[this](int i,float v){write(i,v);});break;}
 case 4:panel.editPreview(execution::X,value);panel.editPreview(execution::Y,other);break;
 case 5:panel.editPreview(execution::Velocity,value);break;
 case 6:break; // One actual ridged surface, S1.
 case 7:panel.auditionPreview();flushAudition();break;
 case 15:panel.editPreview(execution::XVar,value);panel.editPreview(execution::YVar,other);break;
 case 16:panel.editPreview(execution::Rotation,value);break;
 case 17:panel.editPreview(execution::Shape,value);break;
 case 8:browserFocus=!browserFocus;break;
 case 9:panel.pose.resetView();browserFocus=false;break;
 case 10:case 11:panel.pose.motion=!panel.pose.motion;break;
 case 12:panel.pose.yaw=value;panel.pose.pitch=std::clamp(other,-.81f,1.06f);break;
 case 13:panel.pose.zoom=std::clamp(value,.6f,1.8f);browserFocus=other!=0;break;
 case 14:panel.pose.pan.x=value;panel.pose.pan.y=other;break;
 case 50:if(browserGroove>=0)play(keyOff+phrase+browserGroove);browserGroove=std::clamp(int(value),0,4);play(phrase+browserGroove);break;
 case 51:if(browserGroove>=0)play(keyOff+phrase+browserGroove);browserGroove=-1;break;
 case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
 default:return;
 }
 panel.cameraChanged();panel.dirty=true;repaint();
}
