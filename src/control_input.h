#pragma once
// Immediate-mode controls register visible bounds for the next Tab key.
// No per-frame allocations. Mouse activation needs an uninterrupted press
// on the same control and never transfers to an overlapping replacement.
typedef struct {int scope,tab;bool press,release,activate,cancel;} ControlFrame;
static struct {
 ControlFrame frame;
 Rectangle visible[512],pressed,focus;
 int count;
 bool armed,held,focused,seen;
} controlInput;

static bool ControlSame(Rectangle a,Rectangle b){
 return fabsf(a.x-b.x)<2&&fabsf(a.y-b.y)<2&&fabsf(a.width-b.width)<2&&fabsf(a.height-b.height)<2;
}
static bool ControlBefore(Rectangle a,Rectangle b){
 return a.y<b.y||(a.y==b.y&&a.x<b.x);
}
static bool ControlFocused(Rectangle r){return controlInput.focused&&ControlSame(r,controlInput.focus);}
static void ControlBegin(ControlFrame frame){
 bool reset=frame.scope!=controlInput.frame.scope||frame.cancel;
 if(reset||frame.press||!controlInput.held||controlInput.frame.release)controlInput.armed=false;
 if(reset||frame.press||!controlInput.seen)controlInput.focused=false;
 if(!reset&&frame.tab&&controlInput.count){
  // Follow screen order even though the header is painted after the content.
  int edge=0,next=-1;
  for(int i=0;i<controlInput.count;i++){
   Rectangle r=controlInput.visible[i];
   bool reverse=frame.tab<0;
   if(reverse?ControlBefore(controlInput.visible[edge],r):ControlBefore(r,controlInput.visible[edge]))edge=i;
   if(!controlInput.focused||ControlSame(r,controlInput.focus))continue;
   if(reverse?ControlBefore(r,controlInput.focus):ControlBefore(controlInput.focus,r)){
    if(next<0||(reverse?ControlBefore(controlInput.visible[next],r):ControlBefore(r,controlInput.visible[next])))next=i;
   }
  }
  controlInput.focus=controlInput.visible[next<0?edge:next];controlInput.focused=true;
 }
 controlInput.seen=controlInput.held=false;
 controlInput.count=0;controlInput.frame=frame;
}
static bool ControlVisit(Rectangle r,bool hot,bool keyboard){
 ControlFrame* frame=&controlInput.frame;
 if(keyboard){
  if(controlInput.count<(int)(sizeof(controlInput.visible)/sizeof(Rectangle)))controlInput.visible[controlInput.count++]=r;
  if(ControlFocused(r)){
   controlInput.seen=true;
   if(frame->activate){frame->activate=false;return true;}
  }
 }
 if(frame->press&&hot){
  controlInput.pressed=r;controlInput.armed=true;frame->press=false;
 }
 if(controlInput.armed&&ControlSame(r,controlInput.pressed)){
  if(!hot||frame->release)controlInput.armed=false;
  controlInput.held=hot;
  return hot&&frame->release;
 }
 return false;
}
