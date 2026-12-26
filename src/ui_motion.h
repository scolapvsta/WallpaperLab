#pragma once
#include "raylib.h"
#include <math.h>
#include <stdint.h>
#include <stddef.h>

// Immediate-mode motion. Each call samples the same frame clock. A track must
// have been drawn in the previous frame to survive a layout or page change.
typedef struct {
 uint64_t key,frame;
 double start;
 float from,to,duration;
} UiMotionTrack;
static struct {
 double now;
 uint64_t frame;
 int scope;
 bool reduced,active;
 UiMotionTrack tracks[128][4];
} uiMotion;

static void UiMotionBegin(double now,int scope,bool reduced){
 bool reset=!uiMotion.frame||scope!=uiMotion.scope||reduced!=uiMotion.reduced||now<uiMotion.now;
 uiMotion.frame+=reset?2:1;
 uiMotion.now=now;uiMotion.scope=scope;uiMotion.reduced=reduced;uiMotion.active=false;
}
static bool UiMotionActive(void){return uiMotion.active;}

static UiMotionTrack* UiMotionFind(Rectangle r,int channel){
 // Four probes at most. Under pressure an extra control snaps to its target
 // instead of evicting an animation that is still visible.
 const uint64_t factor=UINT64_C(0x9e3779b97f4a7c15);
 uint64_t key=(uint32_t)channel*factor;
 const float bounds[]={r.x,r.y,r.width,r.height};
 for(int i=0;i<4;i++)key=(key^(uint32_t)lroundf(bounds[i]))*factor;
 UiMotionTrack* bucket=uiMotion.tracks[key>>57];
 UiMotionTrack* available=NULL;
 for(int i=0;i<4;i++){
  UiMotionTrack* t=bucket+i;
  if(uiMotion.frame-t->frame>1)available=t;
  else if(t->key==key)return t;
 }
 if(available)*available=(UiMotionTrack){.key=key};
 return available;
}

static float UiMotionValue(Rectangle r,int channel,bool target,float seconds,bool tap){
 float end=target?1:0;
 if(uiMotion.reduced)return tap?1:end;
 UiMotionTrack* t=UiMotionFind(r,channel);
 if(!t)return tap?1:end;
 bool fresh=!t->frame;
 t->frame=uiMotion.frame;
 if(!tap&&(fresh||seconds<=0)){
  t->duration=0;t->to=end;
  return end;
 }
 float value=t->to;
 if(t->duration>0){
  float elapsed=(float)(uiMotion.now-t->start)/t->duration;
  if(elapsed<=0)value=t->from;
  else if(elapsed<1){
   float left=1-elapsed;
   value+=(t->from-t->to)*left*left*left;
  }else t->duration=0;
 }
 if(tap)value=1;
 if(tap||t->to!=end){
  t->from=value;t->to=end;t->start=uiMotion.now;
  t->duration=seconds*fabsf(end-value);
 }
 if(t->duration>0)uiMotion.active=true;
 return value;
}
static float UiTween(Rectangle rect,int channel,bool target,float seconds){
 return UiMotionValue(rect,channel,target,seconds,false);
}
// Press immediately. A quick tap can arrive entirely within one input poll.
static float UiPress(Rectangle rect,bool held,bool tapped){
 return UiMotionValue(rect,3,held,held?0:.12f,tapped&&!held);
}
