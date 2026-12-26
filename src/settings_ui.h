// Deferred overlay menus: opening a choice never changes document geometry.
static int choiceCursor=-1;static bool choiceJustOpened;
static int choiceReserve=0;static bool choiceEnabled=true;
static int choiceScroll=0,choicePending=-1,choiceValue=-1;
enum {CHOICE_COUNT=135};
static Rectangle choiceControls[CHOICE_COUNT],choiceRows[CHOICE_COUNT][128];static int choiceCounts[CHOICE_COUNT];
static bool choiceWheel=false,choiceMulti=false;static bool* choiceChecks=NULL;
static char choiceLabels[128][256];static int choiceSelected=0;static Rectangle choiceList,choiceThumb;
// Shared toggles: boolean switches and arbitrary pairs retain their real values.
static bool choiceToggle[CHOICE_COUNT];static int choiceToggleValue[CHOICE_COUNT];
static bool ToggleRow(Rectangle row,const char* label,const char* state,bool value,bool enabled){
 bool hot=Hot(row,enabled);Color ink=enabled?AppTheme.text:Fade(AppTheme.text,.4f);
 if(*label){
  int labelLines=UiMeasure(label,13)>row.width-76?2:1;
  int h=TextLines(label,row.x,row.y+(state?0:(row.height-labelLines*20)/2),row.width-76,13,2,ink);
  if(state&&*state)TextLines(state,row.x,row.y+h+1,row.width-76,12,2,enabled?muted:Fade(muted,.4f));
 }
 Rectangle track={row.x+row.width-54,row.y+(row.height-24)/2,48,24};
 bool activated=ControlActivated(row,hot,enabled);
 bool next=activated?!value:value;
 float position=UiTween(track,4,next,activated&&ControlFocused(row)?0:.15f);
 float hover=UiTween(track,5,hot,.105f);
 float press=PointerPress(track,hot,hot&&IsMouseButtonDown(MOUSE_BUTTON_LEFT));
 Color off=ColorLerp(surface,AppTheme.text,.22f+.13f*hover);
 Color trackColor=ColorLerp(off,AppTheme.border,position);
 float opacity=enabled?1:.45f;
 Vector2 center={track.x+12+24*position,track.y+12};
 DrawRectangleRounded(track,PixelTheme()?0:1,12,Fade(trackColor,opacity));
 if(hover>0||press>0)DrawRectangleRoundedLinesEx(track,PixelTheme()?0:1,12,1,Fade(AppTheme.border,fmaxf(.55f*hover,.85f*press)));
 // Interpolating opposite thumb colors can erase the thumb mid-transition.
 Color thumb=position>=1?AccentInk():AppTheme.text;
 if(position>0&&position<1){
  unsigned rgb=(trackColor.r<<16)|(trackColor.g<<8)|trackColor.b;
  thumb=LabLuminance(rgb)>.179?BLACK:WHITE;
 }
 thumb=Fade(thumb,opacity);
 float radius=(PixelTheme()?8:9)-(uiMotion.reduced?0:press);
 if(PixelTheme()){
  int side=roundf(radius);
  DrawRectangle(roundf(center.x)-side,center.y-side,2*side,2*side,thumb);
 }else DrawCircleV(center,radius,thumb);
 if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
 return next;
}
static bool SwitchToggle(Rectangle row,const char* label,bool value){return ToggleRow(row,label,NULL,value,!applying);}
static int ToggleHeight(const char* label,const char** options,int w){
 int lines=UiMeasure(label,13)>w-76?2:1,stateLines=options?(fmaxf(UiMeasure(options[0],12),UiMeasure(options[1],12))>w-76?2:1):0;return options?fmaxf(40,lines*20+stateLines*19+3):40;
}
static int ToggleChoice(int id,int x,int* y,int w,const char* label,const char** options,int selected){
 int height=ToggleHeight(label,options,w);Rectangle row={x,*y,w,height};
 choiceControls[id]=(Rectangle){x+w-54,*y+(height-24)/2,48,24};choiceCounts[id]=2;choiceToggle[id]=true;choiceToggleValue[id]=selected;memset(choiceRows[id],0,sizeof(choiceRows[id]));
 if(choiceOpen==id)choiceOpen=-1;
 const char* state=options?(selected>=0&&selected<2?options[selected]:"—"):NULL;
 bool value=selected==1,next=ToggleRow(row,label,state,value,!applying&&choiceEnabled);*y+=height+3;
 return next!=value?(selected<0?0:1-selected):selected;
}
static void Chevron(Vector2 c,bool up,Color ink){
 float dy=up?-2:2;
 DrawLineEx((Vector2){c.x-4,c.y-dy},(Vector2){c.x,c.y+dy},1.6f,ink);
 DrawLineEx((Vector2){c.x,c.y+dy},(Vector2){c.x+4,c.y-dy},1.6f,ink);
}

// Match the presented name, including noncontiguous palette IDs.
static int ChoiceSample(int id,const char* name,Rectangle row){
 if(row.width<168)return 12;
 if(id==38||id==30||id==79){
  int palette=-1;
  if(id==38){
   for(int i=0;i<LAB_DESIGN_COUNT;i++)if(!strcmp(labDesignNames[i],name))palette=LabDefaultPalette(i);
  }else{
   for(int i=0;i<LAB_THEME_COUNT;i++)if(!strcmp(labThemes[i].name,name))palette=i;
  }
  if(palette<0)return 12;
  const LabTheme* sample=&labThemes[palette];
  unsigned tones[]={sample->bg,sample->muted,sample->accent};
  for(int n=0;n<3;n++){
   Vector2 dot={row.x+16+n*10,row.y+row.height/2};
   DrawCircleV(dot,7,Fade(AppTheme.text,.3f));
   DrawCircleV(dot,6,ThemeHex(tones[n]));
  }
  return 52;
 }
 if(id==20){
  int x=row.x+11,y=row.y+row.height/2;
  for(int i=0;i<4;i++){
   Rectangle r={x+i*6,y-5,4,10};
   if(!strcmp(name,lab_tr("Griglia")))r=(Rectangle){x+3+i%2*8,y-7+i/2*8,6,6};
   else if(!strcmp(name,lab_tr("Verticale")))r=(Rectangle){x+5,y-9+i*5,12,3};
   else if(!strcmp(name,lab_tr("Onda")))r.y+=i==1?-4:i==3?4:0;
   DrawRectangleRounded(r,.3f,4,AppTheme.border);
  }
  return 42;
 }
 return 12;
}
static bool ChoiceField(int id,Rectangle box,const char* label,bool enabled){
 bool hot=Hot(box,enabled),open=choiceOpen==id;
 ButtonResponse state=ButtonState(box,hot,hot&&IsMouseButtonDown(MOUSE_BUTTON_LEFT));
 Color face=open?controlHover:ColorLerp(control,controlHover,state.hover);
 ThemePanel(box,.2f,10,enabled?face:Fade(face,.52f));
 DrawButtonResponse(state,open);
 int leading=ChoiceSample(id,label,box);
 if(enabled&&(hot||ControlFocused(box))&&UiMeasure(label,15)>box.width-leading-26)
  UiHint(box,hot,label);
 ControlCaption(box,label,leading,26,enabled?AppTheme.text:muted);
 Chevron((Vector2){box.x+box.width-15,box.y+box.height/2},open,open?AppTheme.border:muted);
 if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
 return ControlActivated(box,hot,enabled);
}
static int ChoiceWithSummary(int id,int x,int* py,int w,const char* label,const char** options,int count,int selected,const char* summary){
 if(count==2&&id<96&&id!=38&&id!=4&&id!=80&&id!=81&&id!=82&&id!=89&&id!=90&&id!=91)return ToggleChoice(id,x,py,w,label,options,selected);
 choiceToggle[id]=false;
 int result=selected;if(choicePending==id){result=choiceValue;choicePending=-1;}
 int y=*py;int cw=*label?fminf(292,w*.60f):w;
 int lines=UiMeasure(label,14)>w-cw-8?2:1;
 TextLines(label,x,y+(lines==2?0:8),w-cw-8,14,2,AppTheme.text);
 Rectangle box={x+w-cw,y,cw-choiceReserve,34};choiceControls[id]=box;choiceCounts[id]=count;*py+=43;
 choiceRegistering=choiceOpen<0||choiceOpen==id||!CheckCollisionPointRec(GetMousePosition(),choiceList);if(!choiceEnabled&&choiceOpen==id)choiceOpen=-1;bool clicked=ChoiceField(id,box,summary?summary:selected>=0&&selected<count?options[selected]:"—",!applying&&choiceEnabled);choiceRegistering=false;
 if(clicked){
  choiceOpen=choiceOpen==id?-1:id;choiceScroll=Clamp(selected-2,0,fmaxf(0,count-7));
  choiceJustOpened=choiceOpen==id;choiceCursor=ControlFocused(box)?(selected<0?0:selected):-1;
 }
 if(choiceOpen==id){choiceSelected=result;choiceMulti=false;choiceChecks=NULL;for(int n=0;n<count&&n<128;n++)snprintf(choiceLabels[n],256,"%s",options[n]);}
 return result;
}
static int Choice(int id,int x,int* py,int w,const char* label,const char** options,int count,int selected){
 return ChoiceWithSummary(id,x,py,w,label,options,count,selected,NULL);
}
// Keep narrow sidebar labels whole and give their values the full row.
static const char* FilterLabel(int x,int* y,int w,const char* label){
 if(w>=340&&UiMeasure(label,14)<=w-fminf(292,w*.60f)-8)return label;
 *y+=TextLines(label,x,*y,w,14,3,AppTheme.text)+4;
 return "";
}
static void MultiChoice(int id,int x,int* y,int w,const char* label,const char** options,int count,bool* selected){
 // Multi-select pairs are independent flags, not a single exclusive switch.
 if(count==2){if(choiceOpen==id)choiceOpen=-1;choiceControls[id].width=0;UiText(label,x,*y,13,AppTheme.text);*y+=24;for(int n=0;n<2;n++){selected[n]=SwitchToggle((Rectangle){x,*y,w,40},options[n],selected[n]);*y+=43;}return;}
 if(choicePending==id){selected[choiceValue]=!selected[choiceValue];choicePending=-1;}
 int number=0;for(int n=0;n<count;n++)number+=selected[n];const char* summary=number?TextFormat(lab_tr("%d selezionate"),number):lab_tr("Tutti");
 // Reuse field geometry and overlay lifecycle without borrowing stack pointers.
 ChoiceWithSummary(id,x,y,w,label,options,count,-1,summary);
 if(choiceOpen==id){choiceMulti=true;choiceChecks=NULL;for(int n=0;n<count;n++)snprintf(choiceLabels[n],256,"%s %s",selected[n]?"✓":"  ",options[n]);}
}
static void ChoiceOverlay(void){
 if(choiceOpen<0)return;
 int id=choiceOpen,count=choiceCounts[id],visible=fminf(7,count);Rectangle box=choiceControls[id];
 if(count<1){choiceOpen=-1;return;}
 bool confirm=false;
 if(!choiceJustOpened&&!recordingKey){
  bool tab=IsKeyPressed(KEY_TAB),reverse=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
  int move=EditKey(KEY_UP)||(tab&&reverse)?-1:EditKey(KEY_DOWN)||tab?1:0;
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||GetMouseWheelMove())choiceCursor=-1;
  if(move||IsKeyPressed(KEY_HOME)||IsKeyPressed(KEY_END)){
   if(choiceCursor<0)choiceCursor=choiceSelected<0?0:choiceSelected;
   choiceCursor=IsKeyPressed(KEY_HOME)?0:IsKeyPressed(KEY_END)?count-1:(choiceCursor+move+count)%count;
   if(choiceCursor<choiceScroll)choiceScroll=choiceCursor;
   if(choiceCursor>=choiceScroll+visible)choiceScroll=choiceCursor-visible+1;
  }
  confirm=choiceCursor>=0&&(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)||IsKeyPressed(KEY_SPACE));
 }
 choiceJustOpened=false;
 float menuWidth=fmaxf(box.width,240);if(id==4||id==80||id==81||id==91||id==124||id==125||id==126)for(int n=0;n<count;n++)menuWidth=fmaxf(menuWidth,UiMeasure(choiceLabels[n],14)+44);menuWidth=fminf(menuWidth,GetScreenWidth()-16);
 choiceList=(Rectangle){box.x,box.y+box.height+4,menuWidth,visible*34+8};choiceList.x=Clamp(choiceList.x,8,GetScreenWidth()-choiceList.width-8);if(choiceList.y+choiceList.height>GetScreenHeight()-12)choiceList.y=box.y-choiceList.height-4;
 Color oldSurface=surface,oldControl=control,oldHover=controlHover,oldLine=lineColor;surface.a=control.a=controlHover.a=lineColor.a=255;
 Rectangle old=inputClip;inputClip=(Rectangle){0,0,GetScreenWidth(),GetScreenHeight()};bool modal=modalDrawing;modalDrawing=true;choiceRendering=true;
 SurfaceShadow(choiceList,12);ThemePanel(choiceList,.06f,8,surface);
 if(CheckCollisionPointRec(GetMousePosition(),choiceList)){static float wheelRest=0;wheelRest+=ScrollInput(choiceList);int steps=truncf(wheelRest);wheelRest-=steps;choiceScroll=Clamp(choiceScroll-steps,0,fmaxf(0,count-visible));}
 memset(choiceRows[id],0,sizeof(choiceRows[id]));for(int n=0;n<visible;n++){int i=n+choiceScroll;Rectangle row={choiceList.x+4,choiceList.y+4+n*34,choiceList.width-20,32};choiceRows[id][i]=row;
  bool hot=Hot(row,true),active=!choiceMulti&&i==choiceSelected;
  float hover=UiTween(row,6,hot,.09f);
  if(hover>0||active)DrawRectangleRounded(row,Corners(row,6),8,ColorLerp(active?control:surface,controlHover,hover));
  int leading=ChoiceSample(id,choiceLabels[i],row);
  ControlCaption(row,choiceLabels[i],leading,active?32:8,active?AppTheme.border:AppTheme.text);
  if(active)Icon(UI_CHECK,(Vector2){row.x+row.width-14,row.y+16},AppTheme.border,true);
  if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
  if(choiceCursor==i)ControlRing(row);
  if(ControlActivated(row,hot,true)||(confirm&&choiceCursor==i)){choicePending=id;choiceValue=i;if(!choiceMulti)choiceOpen=-1;}


 }
 if(count>visible){static bool dragging=false;static float grab=0;float track=choiceList.height-8,h=fmaxf(22,track*visible/count);Rectangle thumb={choiceList.x+choiceList.width-10,choiceList.y+4+(track-h)*choiceScroll/(count-visible),6,h};choiceThumb=thumb;Rectangle hit={thumb.x-4,thumb.y,14,h};if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),hit)){dragging=true;grab=GetMouseY()-thumb.y;}if(dragging){if(IsMouseButtonDown(MOUSE_BUTTON_LEFT))choiceScroll=Clamp(roundf((GetMouseY()-choiceList.y-4-grab)/(track-h)*(count-visible)),0,count-visible);else dragging=false;}ThemePanel(thumb,1,6,dragging?AppTheme.border:muted);}
 if(IsKeyPressed(KEY_ESCAPE)||(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!CheckCollisionPointRec(GetMousePosition(),choiceList)&&!CheckCollisionPointRec(GetMousePosition(),box)))choiceOpen=-1;
 choiceRendering=false;modalDrawing=modal;inputClip=old;surface=oldSurface;control=oldControl;controlHover=oldHover;lineColor=oldLine;
}
static int BoolChoice(int id,int x,int* y,int w,const char* label,bool value){return ToggleChoice(id,x,y,w,label,NULL,value);}

// A shared compact slider. Drafts belong to the caller until mouse release.
#include "setting_number.h"
static Rectangle numberTracks[256];
static Rectangle numberFields[256],numberUp[256],numberDown[256];
static int settingEdit=-1;static TextEdit settingEditor;static char settingText[64],settingKey[48];
static Rectangle settingEditBox;static double settingLo,settingHi,settingScale;
static void SettingNumberText(char* text,int capacity,double value){
 snprintf(text,capacity,"%.3f",value);int n=strlen(text);while(n>0&&text[n-1]=='0')text[--n]=0;if(n>0&&text[n-1]=='.')text[--n]=0;
}
static void CommitSettingNumber(void){
 double value;if(LabParseSettingNumber(settingText,settingLo,settingHi,&value))lab_set_option(settingKey,lround(value*settingScale));settingEdit=-1;
}
// Run before modal shortcuts so Escape cancels just the number being edited.
static bool UpdateSettingNumber(void){
 if(settingEdit<0)return false;
 if(IsKeyPressed(KEY_ESCAPE)){settingEdit=-1;return true;}
 EditInput(&settingEditor,settingText,sizeof(settingText));
 if(EditKey(KEY_UP)||EditKey(KEY_DOWN)){
  double value;if(LabParseSettingNumber(settingText,settingLo,settingHi,&value)){value=Clamp(value+(EditKey(KEY_UP)?1:-1),settingLo,settingHi);SettingNumberText(settingText,sizeof(settingText),value);EditFocus(&settingEditor,settingText,true);}
 }
 if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)||(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!CheckCollisionPointRec(GetMousePosition(),settingEditBox)))CommitSettingNumber();
 return false;
}
static int uiSliderDrag=-1;static Rectangle adjustmentTracks[3],opacityTrack;
static void SliderTrack(Rectangle track,float amount,bool active,bool hot){
    float t=Clamp(amount,0,1);
    float hover=UiTween(track,7,hot||active,.105f);
    float drag=UiTween(track,8,active,active?0:.12f);
    if(active||hot)SetMouseCursor(MOUSE_CURSOR_RESIZE_EW);
    Color rail=ColorLerp(surface,AppTheme.text,.2f+.1f*hover);
    DrawRectangleRounded(track,1,6,rail);
    if(t>0)DrawRectangleRounded((Rectangle){track.x,track.y,track.width*t,track.height},1,6,AppTheme.border);
    Vector2 center={track.x+track.width*t,track.y+track.height/2};
    if(hover>0||drag>0)DrawCircleV(center,11,Fade(AppTheme.border,.11f*hover+.12f*drag));
    DrawCircleV(center,7,surface);
    DrawCircleV(center,5.5f,AppTheme.border);
}
static bool ValueSlider(int id,int x,int* y,int w,const char* label,float* value,float lo,float hi,bool signedValue){
 int top=*y;UiText(label,x,top,14,AppTheme.text);const char* number=signedValue?TextFormat("%+.0f%%",*value*100):TextFormat("%.0f%%",*value*100);UiText(number,x+w-UiMeasure(number,13),top,13,muted);
 Rectangle track={x+5,top+28,w-10,5};if(id==0)opacityTrack=track;else if(id<=3)adjustmentTracks[id-1]=track;
 bool overTrack=Hot((Rectangle){x,top+17,w,26},!applying);
 if(overTrack&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))uiSliderDrag=id;
 bool committed=false;if(uiSliderDrag==id){*value=lo+Clamp((GetMouseX()-track.x)/track.width,0,1)*(hi-lo);if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){uiSliderDrag=-1;committed=true;}}
 float t=(*value-lo)/(hi-lo);SliderTrack(track,t,uiSliderDrag==id,overTrack);*y+=48;return committed;
}

static bool EntrySlider(int x,int* y,int w,const char* label,float* value){
 int top=*y,cw=fminf(292,w*.6f);TextLines(label,x,top+5,w-cw-8,13,2,AppTheme.text);Rectangle box={x+w-cw,top,cw,34};ThemePanel(box,.2f,8,control);opacityTrack=(Rectangle){box.x+10,top+16,cw-66,4};
 bool overTrack=Hot(box,!applying);
 if(overTrack&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))uiSliderDrag=0;bool commit=false;
 if(uiSliderDrag==0){*value=Clamp((GetMouseX()-opacityTrack.x)/opacityTrack.width,0,1)*.3f;if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){uiSliderDrag=-1;commit=true;}}
 themeTransparencyPreview=uiSliderDrag==0?*value*100:-1;
 SliderTrack(opacityTrack,*value/.3f,uiSliderDrag==0,overTrack);UiText(TextFormat("%.0f%%",*value*100),box.x+cw-42,top+10,12,muted);*y+=43;return commit;
}

// Compact setting slider with explicit units; values persist on release.
static bool NumberSlider(int id,int x,int* y,int w,const char* label,float* value,float lo,float hi,const char* suffix){
 int top=*y;TextLines(label,x,top,w-90,14,2,AppTheme.text);const char* number=TextFormat(!strcmp(suffix,"×")?"%.2f%s":"%.0f%s",*value,suffix);UiText(number,x+w-UiMeasure(number,13),top,13,muted);Rectangle track={x+5,top+28,w-10,4};numberTracks[id]=track;
 bool overTrack=Hot((Rectangle){x,top+18,w,25},!applying);
 if(overTrack&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))uiSliderDrag=id;
 if(hi<=lo)hi=lo+.0001f;
 bool commit=false;if(uiSliderDrag==id){*value=lo+Clamp((GetMouseX()-track.x)/track.width,0,1)*(hi-lo);if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){uiSliderDrag=-1;commit=true;}}
 SliderTrack(track,(*value-lo)/(hi-lo),uiSliderDrag==id,overTrack);*y+=48;return commit;
}
static bool NumberStepButton(Rectangle box,bool up,bool enabled){
 bool clicked=Button(box,"",false,enabled);float cx=box.x+box.width/2,cy=box.y+box.height/2,dy=up?-1:1;Color ink=enabled?AppTheme.text:Fade(AppTheme.text,.35f);
 DrawLineEx((Vector2){cx,cy-dy*5},(Vector2){cx,cy+dy*5},1.5f,ink);DrawLineEx((Vector2){cx-4,cy+dy},(Vector2){cx,cy+dy*5},1.5f,ink);DrawLineEx((Vector2){cx+4,cy+dy},(Vector2){cx,cy+dy*5},1.5f,ink);return clicked;
}
static void EditableTimingSlider(int id,int x,int* y,int w,const char* label,const char* key){
 bool duration=!strcmp(key,"awww_duration");double scale=duration?1000:1,lo=duration?.1:1,hi=duration?10:100;
 int top=*y;float value=lab_option(key)/scale;Rectangle field={x+w-148,top-3,92,26},up={x+w-52,top-3,24,26},down={x+w-24,top-3,24,26},track={x+5,top+33,w-10,4};
 numberFields[id]=field;numberUp[id]=up;numberDown[id]=down;numberTracks[id]=track;
 if(uiSliderDrag==id){value=lo+Clamp((GetMouseX()-track.x)/track.width,0,1)*(hi-lo);value=duration?roundf(value*10)/10:roundf(value);}
 TextLines(label,x,top,w-160,14,2,AppTheme.text);
 bool hot=Hot(field,!applying);ThemePanel(field,.15f,6,settingEdit==id?controlHover:control);
 if(hot){SetMouseCursor(MOUSE_CURSOR_IBEAM);if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){SetRecording(false);settingEdit=id;settingEditBox=field;settingLo=lo;settingHi=hi;settingScale=scale;snprintf(settingKey,sizeof(settingKey),"%s",key);SettingNumberText(settingText,sizeof(settingText),value);EditFocus(&settingEditor,settingText,true);}}
 if(settingEdit==id){settingEditBox=field;EditDraw(&settingEditor,settingText,(Rectangle){field.x+7,field.y+2,field.width-(duration?26:14),22},13,true);}
 else{char text[64];SettingNumberText(text,sizeof(text),value);UiText(text,field.x+7,field.y+7,13,AppTheme.text);}
 if(duration)UiText("s",field.x+field.width-15,field.y+7,12,muted);
 if(NumberStepButton(up,true,!applying&&value<hi))lab_set_option(key,lround(fmin(hi,value+1)*scale));
 if(NumberStepButton(down,false,!applying&&value>lo))lab_set_option(key,lround(fmax(lo,value-1)*scale));
 bool overTrack=Hot((Rectangle){x,top+25,w,21},!applying);
 if(overTrack&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))uiSliderDrag=id;
 if(uiSliderDrag==id){value=lo+Clamp((GetMouseX()-track.x)/track.width,0,1)*(hi-lo);if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){uiSliderDrag=-1;value=duration?roundf(value*10)/10:roundf(value);lab_set_option(key,lround(value*scale));}}
 float t=Clamp((value-lo)/(hi-lo),0,1);SliderTrack(track,t,uiSliderDrag==id,overTrack);*y+=50;
}
static void SettingSlider(int id,int x,int* y,int w,const char* label,const char* key,int lo,int hi,const char* suffix){
 if(!strcmp(key,"awww_duration")||!strcmp(key,"awww_step")){EditableTimingSlider(id,x,y,w,label,key);return;}
 static float drafts[32];int at=id-100;if(uiSliderDrag!=id)drafts[at]=lab_option(key);if(NumberSlider(id,x,y,w,label,&drafts[at],lo,hi,suffix))lab_set_option(key,lroundf(drafts[at]));
}
