#include "raylib.h"
#include "ui_motion.h"
#include <stdio.h>

#define CHECK(test) do { if(!(test)){fprintf(stderr,"%d: %s\n",__LINE__,#test);return 1;} } while(0)

int main(void){
 const Rectangle row={10,20,90,40};
 double now=0;
 UiMotionBegin(now,1,false);
 CHECK(UiTween(row,1,true,.15f)==1); // No entrance on an already-enabled setting.
 CHECK(UiTween(row,2,false,.15f)==0);
 CHECK(!UiMotionActive());
 // The channel and horizontal offset must distinguish adjacent overlays.
 Rectangle near=row;near.x=8;
 CHECK(UiPress(near,false,false)==0);
 CHECK(UiTween(row,1,true,.15f)==1&&!UiMotionActive());

 // Change direction at 30% and 70%, including a slow-motion run. Compare
 // against a second control following the original path until the same instant.
 for(int pass=0;pass<4;pass++){
  float seconds=pass<2?.15f:1.5f;
  double turn=pass%2?.7:.3;
  UiMotionBegin(++now,pass+2,false);
  UiTween(row,1,false,seconds);UiTween(row,2,false,seconds);
  UiMotionBegin(now+=.01,pass+2,false);
  CHECK(UiTween(row,1,true,seconds)==0);
  CHECK(UiTween(row,2,true,seconds)==0);
  CHECK(UiMotionActive());
  UiMotionBegin(now+=turn*seconds,pass+2,false);
  float at=UiTween(row,1,false,seconds);
  CHECK(at>0&&at<1&&at==UiTween(row,2,true,seconds));
  CHECK(UiTween(row,1,false,seconds)==at); // A second draw cannot advance the clock.
  UiMotionBegin(now+=seconds*.1,pass+2,false);
  CHECK(UiTween(row,1,false,seconds)<at);
  UiMotionBegin(now+=seconds,pass+2,false);
  CHECK(UiTween(row,1,false,seconds)==0);
  CHECK(!UiMotionActive());
 }

 // Five interrupted changes must finish on the last logical state.
 UiMotionBegin(++now,8,false);
 UiTween(row,1,false,.15f);
 for(int n=0;n<5;n++){
  UiMotionBegin(now+=.04,8,false);
  float value=UiTween(row,1,n%2==0,.15f);
  CHECK(value>=0&&value<=1&&UiMotionActive());
 }
 UiMotionBegin(++now,8,false);
 CHECK(UiTween(row,1,true,.15f)==1&&!UiMotionActive());

 // A press/release pair in one event poll still gives a visible release tail.
 CHECK(UiPress(row,false,true)==1&&UiMotionActive());
 UiMotionBegin(now+=.035,8,false);
 float release=UiPress(row,false,false);
 CHECK(release>0&&release<1);
 UiMotionBegin(now+=.02,8,false);
 CHECK(UiPress(row,true,false)==1);
 UiMotionBegin(now+=.01,8,false);
 CHECK(UiPress(row,false,false)==1&&UiMotionActive());
 UiMotionBegin(now+=.01,8,true);
 CHECK(UiPress(row,false,false)==0);
 CHECK(UiPress(row,false,true)==1&&!UiMotionActive());
 CHECK(UiTween(row,1,false,.15f)==0&&!UiMotionActive());
 UiMotionBegin(now+=.01,8,false);
 CHECK(UiTween(row,1,false,.15f)==0&&!UiMotionActive());
 CHECK(UiTween(row,1,true,0)==1&&!UiMotionActive());

 // A page switch and a hidden control must never inherit another row's motion.
 UiMotionBegin(now+=.01,9,false);
 CHECK(UiTween(row,1,false,.15f)==0&&!UiMotionActive());
 UiMotionBegin(now+=.01,9,false);
 UiMotionBegin(now+=.01,9,false);
 CHECK(UiTween(row,1,true,.15f)==1&&!UiMotionActive());

 // Paused controls and backward clock jumps cannot preserve stale motion.
 UiMotionBegin(now+=.01,9,false);
 CHECK(UiTween(row,1,false,.15f)==1&&UiMotionActive());
 UiMotionBegin(now+=.01,9,false);
 CHECK(!UiMotionActive());
 UiMotionBegin(now-=.02,9,false);
 CHECK(UiTween(row,1,false,.15f)==0&&!UiMotionActive());

 // Saturation is bounded. An idle catalog must not keep scheduling frames.
 for(int frame=0;frame<4;frame++){
  UiMotionBegin(now+=.01,10,false);
  for(int n=0;n<3000;n++){
   Rectangle r={10,n*40,90,40};
   CHECK(UiTween(r,21,n%2,.12f)==n%2);
  }
  CHECK(!UiMotionActive());
 }
 return 0;
}
