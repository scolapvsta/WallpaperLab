// Feed individual frames to the selector's release and keyboard state machine.
#include "raylib.h"
#include <stdio.h>
#include <math.h>
#include "control_input.h"
#define CHECK(test) do{if(!(test)){fprintf(stderr,"%d: %s\n",__LINE__,#test);return 1;}}while(0)
int main(void){
 Rectangle a={10,10,80,40},b={100,10,80,40},c={10,70,80,40};
 ControlBegin((ControlFrame){.press=true});
 CHECK(!ControlVisit(a,true,true));
 ControlBegin((ControlFrame){.release=true});
 CHECK(ControlVisit(a,true,true));
 CHECK(!ControlVisit(a,true,true));
 ControlBegin((ControlFrame){.press=true});ControlVisit(a,true,true);
 ControlBegin((ControlFrame){0});ControlVisit(a,false,true);
 ControlBegin((ControlFrame){.release=true});CHECK(!ControlVisit(a,true,true));
 ControlBegin((ControlFrame){.press=true});ControlVisit(a,true,true);
 ControlBegin((ControlFrame){.release=true});CHECK(!ControlVisit(b,true,true));
 ControlBegin((ControlFrame){.press=true});ControlVisit(a,true,true);
 ControlBegin((ControlFrame){.release=true,.scope=1});CHECK(!ControlVisit(a,true,true));
 ControlBegin((ControlFrame){.press=true});ControlVisit(a,true,true);
 ControlBegin((ControlFrame){0}); // Control disappeared while held.
 ControlBegin((ControlFrame){.release=true});CHECK(!ControlVisit(a,true,true));
 ControlBegin((ControlFrame){0});
 ControlVisit(c,false,true);ControlVisit(b,false,true);ControlVisit(a,false,true);
 ControlBegin((ControlFrame){.tab=1});
 CHECK(ControlFocused(a));ControlVisit(c,false,true);ControlVisit(a,false,true);ControlVisit(b,false,true);
 ControlBegin((ControlFrame){.tab=-1});CHECK(ControlFocused(c));
 ControlVisit(c,false,true);ControlVisit(b,false,true);ControlVisit(a,false,true);
 ControlBegin((ControlFrame){.activate=true});CHECK(!ControlVisit(a,false,true));CHECK(ControlVisit(c,false,true));CHECK(!ControlVisit(c,false,true));
 ControlBegin((ControlFrame){.activate=true,.scope=1});CHECK(!ControlVisit(c,false,true));
 return 0;
}
