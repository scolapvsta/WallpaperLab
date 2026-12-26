static bool quitWallpaperLab=false;
// Native library shell shared by Library, Carousel and Settings.
// Kept separate from the transient compositor popup renderer.
#include "library_layout.h"
static RenderTexture2D uiCanvas;static bool uiCanvasActive=false;
static int iconIndex=-1;
static int displayDragging=-1,displaySelected=0;
static Vector2 displayMapOrigin,displayDragMouse,displayDragPosition;
static float displayMapScale=1;
static Color surface,control,controlHover,muted,lineColor;
static int page=0,settingsTab=4,deleteIndex=-1,filterType=0,filterAudio=0,filterSource=0;
static bool transitionPreview=false,switcherPreview=false,transitionDrawing=false,switcherPreviewBlocks=false;
static int animationCustomize=0;static double animationOpened=0;
static int choiceOpen=-1;static bool choiceRendering=false,choiceRegistering=false;
static bool deleteReady=false;
static double deleteOpenedAt=0;
static void RequestDelete(int index){deleteIndex=index;deleteReady=false;deleteOpenedAt=GetTime();}
static bool wholeResGroups[6]={0};
static bool selectedResolutions[64]={0},resolutionGroups[6]={true,true,false,false,false,false};
static int libraryPage=1,libraryTotal=0;static bool libraryDirty=true;
static float filterSize=260;static bool filterResizing=false;
static float filterScroll=0,filterScrollDraw=0,filterWidth=0;
static Rectangle resolutionRows[64],resolutionHeaders[6],settingsTabs[9],themeChoices[64],languageChoices[32],densityChoices[3],fontChoices[96],fontControl,shortcutControl,languageControl,variantChoices[2];
static bool uiSmoke=false,detailResizing=false,variantOpen=false;
static float inspectorSize=390;

static Texture2D liveTexture={0};static int liveItem=-1;
static double liveLastFrame=0;
static bool scanning=false,fontMenu=false,languageMenu=false;static float settingsExtent=900;
static bool displayPopup=false;static float displayPopupScroll=0,displayPopupScrollDraw=0;
static bool settingsOpen=false,filtersOpen=false,detailOpen=false,recordingKey=false;
static bool deleted[MAX_POSSIBLE_WALLPAPERS]={0},modalDrawing=false,inputBlocked=false;
static float starPulse[MAX_POSSIBLE_WALLPAPERS]={0},detailWidth=0,detailScroll=0,settingsScroll=0,detailScrollDraw=0,settingsScrollDraw=0;
static Rectangle libraryCards[MAX_POSSIBLE_WALLPAPERS],inspectorPreviewRect;
static Rectangle inputClip,headerFilter,headerMoon,headerRefresh,headerDisplay,headerSettings,headerLibrary,headerCarousel,headerWorkshop,headerIntegrations,headerLogin,headerImport,headerPower,headerDecoration;
static char notice[256]="";
static char startupError[1024]="";
static void StartLibraryScan(void){if(lab_rescan_start()){scanning=true;notice[0]=0;}}
static const int headerHeight=164,statusHeight=42;
#include "ui_theme.h"
static float SmoothScroll(float current,float target){if(lab_option("reduce_motion"))return target;return fabsf(current-target)<.1f?target:Lerp(current,target,1-expf(-GetFrameTime()*21));}
#include "shaped_text.h"
static void CyberWordmark(float left,float right,float y){
 ShapedText* title=ShapeFamily("2077",54,lab_option("general_font_enabled")?lab_font_family():"Orbitron");
 ShapedText* tag=ShapeFamily("N E O N  /  D I S T R I C T",14,lab_option("general_font_enabled")?lab_font_family():"Rajdhani");
 // Keep the entire animated mark inside the first header row, including custom
 // font metrics, its subtitle, barcode and glitch offsets. The toolbar starts at 89.
 float naturalWidth=fmaxf(title->width+74,tag->width+12),naturalHeight=fmaxf(86,fmaxf(title->height+3,64+tag->height));
 float scale=fminf(1,72/naturalHeight),width=naturalWidth*scale;
 if(right-left<width)return;
 float x=right-width+10*scale;headerDecoration=(Rectangle){right-width,y-2*scale,width,naturalHeight*scale};
 bool glitch=!lab_option("reduce_motion")&&fmodf(GetTime(),1.8f)<.32f;
 if(glitch){DrawTextureEx(title->texture,(Vector2){x-3*scale,y+scale},0,scale,Fade(CyberSecondary(),.55f));DrawTextureEx(title->texture,(Vector2){x+3*scale,y-scale},0,scale,Fade(AppTheme.border,.45f));}
 DrawTextureEx(title->texture,(Vector2){x,y},0,scale,AppTheme.border);
 if(glitch){for(int n=0;n<3;n++){float sy=9+n*13,dx=sinf(GetTime()*75+n)*7;DrawTexturePro(title->texture,(Rectangle){0,sy,title->width,3},(Rectangle){x+dx*scale,y+sy*scale,title->width*scale,3*scale},(Vector2){0},0,CyberSecondary());}}
 DrawTextureEx(tag->texture,(Vector2){x+2*scale,y+62*scale},0,scale,CyberSecondary());
 DrawLine(x+2*scale,y+82*scale,x+(title->width+20)*scale,y+82*scale,Fade(AppTheme.border,.5f));
 for(int n=0;n<9;n++)DrawRectangle(x+(title->width+26+n*4)*scale,y+5*scale,fmaxf(1,(n%3?1:2)*scale),43*scale,Fade(CyberSecondary(),.4f));
}
static void CyberInterfaceFX(int w,int h){
 static const char* codes[]={"01001","10110","00101","11010","01100","10011"};
 float t=lab_option("reduce_motion")?0:GetTime();int phase=(int)(t*3)%6;
 for(int n=0;n<3;n++){
  if(page==0&&!detailOpen&&!libraryTotal){
   ShapedText* bits=ShapeFamily(codes[(phase+n)%6],10,lab_option("general_font_enabled")?lab_font_family():"Rajdhani");
   DrawTexture(bits->texture,w-42,185+n*90,Fade(CyberSecondary(),.24f));
  }
  DrawRectangle(w-6,185+n*90+(int)(t*16)%20,2,16,Fade(AppTheme.border,.35f));
 }
 if(!lab_option("reduce_motion")&&fmodf(t,5.2f)<.10f){DrawRectangle(12,70,w*.14f,2,Fade(CyberSecondary(),.6f));DrawRectangle(w-220,h-46,120,2,Fade(AppTheme.border,.6f));}
}
// Pango shapes every nonempty label, including fallback scripts. No second
// set of per-library glyph atlases is needed at startup or after a rescan.
static void UiText(const char* text,int x,int y,int size,Color color){
    if(text && *text)DrawTexture(Shape(text,size)->texture,x,y,color);
}
static int UiMeasure(const char* text,int size){
    return text && *text ? MeasureShaped(text,size) : 0;
}

// All control captions share shaping, UTF-8 truncation and actual line-height centering.
static void ControlCaption(Rectangle r,const char* label,int leading,int trailing,Color ink){
 int size=15,left=leading?leading:12,right=trailing?trailing:12;
 int available=r.width-left-right;
 if(!*label||available<=0)return;
 while(size>(PixelTheme()?12:14)&&UiMeasure(label,size)>available)size--;
 char shown[518];
 if(UiMeasure(label,size)>available){
     int n=0;
     while(label[n]&&n<510){
         int bytes=0;
         GetCodepointNext(label+n,&bytes);
         if(bytes<=0)break;
         memcpy(shown+n,label+n,bytes);
         strcpy(shown+n+bytes,"…");
         if(UiMeasure(shown,size)>available)break;
         n+=bytes;
     }
     if(!n)return;
     strcpy(shown+n,"…");
     label=shown;
 }
 ShapedText* shaped=Shape(label,size);
 DrawTexture(shaped->texture,roundf(r.x+left+(leading?0:(available-shaped->width)/2)),
             roundf(r.y+(r.height-shaped->height)/2),ink);
}
static bool Hot(Rectangle r,bool enabled){return enabled&&(!(switcherPreview||animationCustomize)||transitionDrawing||choiceRendering)&&!switcherPreviewBlocks&&(!transitionPreview||transitionDrawing||choiceRendering)&&(choiceOpen<0||choiceRendering||choiceRegistering)&&(!inputBlocked||modalDrawing)&&CheckCollisionPointRec(GetMousePosition(),inputClip)&&CheckCollisionPointRec(GetMousePosition(),r);}
#include "control_input.h"
static void ControlRing(Rectangle r){
 DrawRectangleLinesEx(r,3,AppTheme.text);
 DrawRectangleLinesEx((Rectangle){r.x+1,r.y+1,r.width-2,r.height-2},1,surface);
}
static bool ControlActivated(Rectangle r,bool hot,bool enabled){
 if(!enabled)return false;
 bool visible=r.x+r.width/2>=inputClip.x&&r.x+r.width/2<inputClip.x+inputClip.width&&
              r.y+r.height/2>=inputClip.y&&r.y+r.height/2<inputClip.y+inputClip.height;
 bool keyboard=visible&&choiceOpen<0&&(!inputBlocked||modalDrawing)&&!switcherPreviewBlocks&&
               (!(switcherPreview||animationCustomize||transitionPreview)||transitionDrawing);
 if(keyboard&&ControlFocused(r))ControlRing(r);
 return ControlVisit(r,hot,keyboard);
}
static float ScrollInput(Rectangle area){
 static Rectangle owner;static Vector2 lastMiddle;bool over=CheckCollisionPointRec(GetMousePosition(),area);if(choiceOpen>=0&&!choiceRendering)return 0;
 if(over&&IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)){owner=area;lastMiddle=GetMousePosition();}
 float wheel=over?GetMouseWheelMove():0;
 if(IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)&&owner.x==area.x&&owner.y==area.y&&owner.width==area.width){SetMouseCursor(MOUSE_CURSOR_RESIZE_NS);Vector2 mouse=GetMousePosition();wheel+=(mouse.y-lastMiddle.y)/48.f;lastMiddle=mouse;}
 return wheel;
}
static bool Button(Rectangle r,const char* label,bool active,bool enabled){
    bool hot=Hot(r,enabled);ButtonResponse state=ButtonFace(r,hot);
    Color bg=active?AppTheme.border:ColorLerp(control,controlHover,state.hover);if(active)bg.a=control.a;
    ThemeButton(state.face,enabled?bg:Fade(bg,0.45f),true);DrawButtonResponse(state,active);
    Color ink=active?AccentInk():AppTheme.text;
    ControlCaption(r,label,0,0,enabled?ink:Fade(ink,.45f));
    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return ControlActivated(r,hot,enabled);
}
static bool DangerButton(Rectangle r,const char* label,bool enabled){
 Color before=control,hover=controlHover,ink=AppTheme.text;Color red=lab_option("light_theme")?(Color){181,45,65,255}:(Color){169,48,69,255};red.a=before.a;control=red;controlHover=ColorLerp(red,WHITE,.09f);AppTheme.text=(Color){255,245,247,255};bool clicked=Button(r,label,false,enabled);control=before;controlHover=hover;AppTheme.text=ink;return clicked;
}
static void StarIcon(Vector2 c,float radius,Color color,bool filled){
    Vector2 points[10];for(int n=0;n<10;n++){float a=(-90+n*36)*DEG2RAD,r=radius*(n%2?0.46f:1);points[n]=(Vector2){c.x+cosf(a)*r,c.y+sinf(a)*r};}
    for(int n=0;n<10;n++){if(filled)DrawTriangle(c,points[(n+1)%10],points[n],color);DrawLineEx(points[n],points[(n+1)%10],1.6f,color);}
}
typedef enum {UI_STAR,UI_TRASH,UI_GEAR,UI_MOON,UI_SEARCH,UI_FILTER,UI_CLOSE,UI_PLAY,UI_LIVE,UI_LOGO,UI_KEY,UI_EYE,UI_LIBRARY,UI_CAROUSEL,UI_REFRESH,UI_DISPLAY,UI_DOWNLOAD,UI_CHECK,UI_IMPORT,UI_CUSTOM,UI_LEFT,UI_RIGHT,UI_POWER} UiIcon;
static Texture2D iconAtlas;
static void IconRaw(UiIcon icon,Vector2 c,Color ink,bool fill){
    switch(icon){
    case UI_POWER:DrawRing(c,7.5f,9.5f,-48,228,40,ink);DrawLineEx((Vector2){c.x,c.y-12},(Vector2){c.x,c.y-1},2.6f,ink);break;
    case UI_STAR:StarIcon(c,10,ink,fill);break;
    case UI_TRASH:
        DrawLineEx((Vector2){c.x-8,c.y-6},(Vector2){c.x+8,c.y-6},1.8f,ink);
        DrawLineEx((Vector2){c.x-3,c.y-10},(Vector2){c.x+3,c.y-10},1.8f,ink);
        DrawRectangleRoundedLinesEx((Rectangle){c.x-6,c.y-3,12,13},0.15f,4,1.8f,ink);
        DrawLineEx((Vector2){c.x-2,c.y},(Vector2){c.x-2,c.y+6},1.5f,ink);DrawLineEx((Vector2){c.x+2,c.y},(Vector2){c.x+2,c.y+6},1.5f,ink);break;
    case UI_GEAR:
        DrawRing(c,5,8,0,360,32,ink);
        for(int n=0;n<8;n++){float a=n*PI/4;DrawLineEx((Vector2){c.x+cosf(a)*8,c.y+sinf(a)*8},(Vector2){c.x+cosf(a)*11,c.y+sinf(a)*11},3,ink);}break;
    case UI_MOON:
        DrawCircleSector(c,10,50,310,36,ink);DrawCircleSector((Vector2){c.x+4,c.y-3},8,55,305,30,fill?controlHover:control);break;
    case UI_CHECK:DrawRing(c,9.2f,10.8f,0,360,48,ink);DrawLineEx((Vector2){c.x-5,c.y},(Vector2){c.x-1,c.y+4},2,ink);DrawLineEx((Vector2){c.x-1,c.y+4},(Vector2){c.x+6,c.y-4},2,ink);break;
    case UI_IMPORT:DrawRectangleRoundedLinesEx((Rectangle){c.x-10,c.y-6,20,15},.15f,6,1.7f,ink);DrawLineEx((Vector2){c.x-9,c.y-9},(Vector2){c.x-2,c.y-9},1.7f,ink);DrawLineEx((Vector2){c.x,c.y-2},(Vector2){c.x,c.y+5},1.7f,ink);DrawLineEx((Vector2){c.x-4,c.y+1},(Vector2){c.x+4,c.y+1},1.7f,ink);break;
    case UI_DOWNLOAD:DrawLineEx((Vector2){c.x,c.y-10},(Vector2){c.x,c.y+3},2,ink);DrawLineEx((Vector2){c.x-5,c.y-1},(Vector2){c.x,c.y+4},2,ink);DrawLineEx((Vector2){c.x,c.y+4},(Vector2){c.x+5,c.y-1},2,ink);DrawLineEx((Vector2){c.x-9,c.y+2},(Vector2){c.x-9,c.y+9},2,ink);DrawLineEx((Vector2){c.x-9,c.y+9},(Vector2){c.x+9,c.y+9},2,ink);DrawLineEx((Vector2){c.x+9,c.y+9},(Vector2){c.x+9,c.y+2},2,ink);break;
    case UI_SEARCH:DrawRing((Vector2){c.x-2,c.y-2},5.2f,6.8f,0,360,40,ink);DrawLineEx((Vector2){c.x+3,c.y+3},(Vector2){c.x+9,c.y+9},2,ink);break;
    case UI_FILTER:
        for(int n=0;n<3;n++){float y=c.y-7+n*7;DrawLineEx((Vector2){c.x-10,y},(Vector2){c.x+10,y},1.6f,ink);DrawCircle(c.x+(n%2?4:-4),y,3,ink);}break;
    case UI_CLOSE:DrawLineEx((Vector2){c.x-6,c.y-6},(Vector2){c.x+6,c.y+6},1.8f,ink);DrawLineEx((Vector2){c.x+6,c.y-6},(Vector2){c.x-6,c.y+6},1.8f,ink);break;
    case UI_PLAY:DrawTriangle((Vector2){c.x-5,c.y-8},(Vector2){c.x-5,c.y+8},(Vector2){c.x+8,c.y},ink);break;
    case UI_LIVE:DrawRectangleRoundedLinesEx((Rectangle){c.x-10,c.y-7,20,14},0.2f,4,1.8f,ink);DrawLineEx((Vector2){c.x-5,c.y+11},(Vector2){c.x+5,c.y+11},1.8f,ink);break;
    case UI_EYE:for(int n=0;n<48;n++){float a=n*2*PI/48,b=(n+1)*2*PI/48;DrawLineEx((Vector2){c.x+cosf(a)*11,c.y+sinf(a)*7},(Vector2){c.x+cosf(b)*11,c.y+sinf(b)*7},1.6f,ink);}DrawCircleV(c,3,ink);break;
    case UI_LIBRARY:for(int y=-1;y<=1;y+=2)for(int x=-1;x<=1;x+=2)DrawRectangleRoundedLinesEx((Rectangle){c.x+x*5-3,c.y+y*5-3,7,7},.2f,4,1.5f,ink);break;
    case UI_CAROUSEL:DrawRectangleRoundedLinesEx((Rectangle){c.x-6,c.y-9,12,18},.2f,6,1.6f,ink);DrawLineEx((Vector2){c.x-10,c.y-5},(Vector2){c.x-10,c.y+5},1.6f,ink);DrawLineEx((Vector2){c.x+10,c.y-5},(Vector2){c.x+10,c.y+5},1.6f,ink);break;
    case UI_DISPLAY:DrawRectangleRoundedLinesEx((Rectangle){c.x-10,c.y-8,20,13},.18f,6,1.8f,ink);DrawLineEx((Vector2){c.x,c.y+5},(Vector2){c.x,c.y+9},1.8f,ink);DrawLineEx((Vector2){c.x-6,c.y+10},(Vector2){c.x+6,c.y+10},1.8f,ink);break;
    case UI_REFRESH:{
        float rotation=(scanning||(page==3&&lab_ws_number(-1,"busy")))?GetTime()*220:0;
        for(int side=0;side<2;side++){
            float start=rotation-60+side*180,end=start+130;DrawRing(c,7,8.8f,start,end,24,ink);
            float a=end*DEG2RAD;Vector2 tip={c.x+7.9f*cosf(a),c.y+7.9f*sinf(a)},t={-sinf(a),cosf(a)},n={cosf(a),sinf(a)};
            DrawTriangle((Vector2){tip.x+t.x*3,tip.y+t.y*3},(Vector2){tip.x-t.x*3+n.x*3.6f,tip.y-t.y*3+n.y*3.6f},(Vector2){tip.x-t.x*3-n.x*3.6f,tip.y-t.y*3-n.y*3.6f},ink);
        }}break;
    case UI_KEY:DrawRectangleRoundedLinesEx((Rectangle){c.x-11,c.y-8,22,16},0.2f,4,1.8f,ink);for(int n=0;n<3;n++)DrawCircle(c.x-6+n*6,c.y-2,1.3f,ink);DrawLineEx((Vector2){c.x-5,c.y+4},(Vector2){c.x+5,c.y+4},1.5f,ink);break;
    case UI_CUSTOM:DrawLineEx((Vector2){c.x-8,c.y+8},(Vector2){c.x+5,c.y-5},3,ink);DrawCircleV((Vector2){c.x+7,c.y-7},3,ink);for(int n=0;n<4;n++){float a=n*PI/2;DrawLineEx((Vector2){c.x-7+cosf(a)*3,c.y-7+sinf(a)*3},(Vector2){c.x-7+cosf(a)*6,c.y-7+sinf(a)*6},1.5f,ink);}break;
    case UI_LEFT:case UI_RIGHT:{float sign=icon==UI_LEFT?-1:1;DrawLineEx((Vector2){c.x-sign*4,c.y-7},(Vector2){c.x+sign*3,c.y},2,ink);DrawLineEx((Vector2){c.x+sign*3,c.y},(Vector2){c.x-sign*4,c.y+7},2,ink);}break;
    case UI_LOGO:
        DrawRectangleRoundedLinesEx((Rectangle){c.x-16,c.y-16,32,32},0.3f,12,1.8f,ink);
        DrawLineEx((Vector2){c.x-11,c.y+9},(Vector2){c.x-2,c.y-3},2,ink);DrawLineEx((Vector2){c.x-2,c.y-3},(Vector2){c.x+4,c.y+3},2,ink);DrawLineEx((Vector2){c.x+4,c.y+3},(Vector2){c.x+10,c.y-5},2,ink);DrawCircle(c.x+6,c.y-9,2.5f,ink);break;
    }
}
static RenderTexture2D iconAtlasTarget;
static void InitIconAtlas(void){iconAtlasTarget=LoadRenderTexture(40*3*(UI_POWER+1),40*3*2);BeginTextureMode(iconAtlasTarget);ClearBackground(BLANK);rlPushMatrix();rlScalef(3,3,1);for(int row=0;row<2;row++)for(int n=0;n<=UI_POWER;n++)IconRaw(n,(Vector2){n*40+20,row*40+20},WHITE,row);rlPopMatrix();EndTextureMode();iconAtlas=iconAtlasTarget.texture;GenTextureMipmaps(&iconAtlas);SetTextureFilter(iconAtlas,TEXTURE_FILTER_TRILINEAR);}
static void Icon(UiIcon icon,Vector2 c,Color ink,bool fill){if(!iconAtlas.id){IconRaw(icon,c,ink,fill);return;}DrawTexturePro(iconAtlas,(Rectangle){icon*120,fill?0:120,120,-120},(Rectangle){c.x-20,c.y-20,40,40},(Vector2){0},0,ink);}
static void UiHint(Rectangle r,bool hot,const char* text);
static bool GlyphButton(Rectangle r,UiIcon icon,bool active,bool enabled,const char* label){
    bool hot=Hot(r,enabled);bool star=icon==UI_STAR;
    if(enabled&&(hot||ControlFocused(r))){
        if(icon==UI_CLOSE)UiHint(r,hot,lab_tr("Chiudi"));
        if(icon==UI_KEY&&!recordingKey)UiHint(r,hot,lab_tr("Registra una scorciatoia"));
        if(icon==UI_GEAR&&(!label||!*label))UiHint(r,hot,lab_tr(ControlSame(r,headerSettings)?"Impostazioni":"Apri i dettagli"));
    }ButtonResponse state=ButtonFace(r,hot);
    Color bg=active?controlHover:ColorLerp(control,controlHover,state.hover);if(icon==UI_KEY&&active&&recordingKey)bg=(Color){26,89,55,255};
    if(PixelTheme()){
        Color tone=icon==UI_POWER||icon==UI_TRASH?ThemeHex(0xff3049):icon==UI_IMPORT?ThemeHex(0x71ff28):icon==UI_FILTER||star?ThemeHex(0xffcf00):icon==UI_REFRESH||icon==UI_LIBRARY?ThemeHex(0x2474ff):icon==UI_DISPLAY?ArcadeCyan():AppTheme.border;
        bg=ColorLerp(surface,tone,active?.68f:.38f+.22f*state.hover);bg.a=control.a;
    }
    ThemeButton(state.face,enabled?bg:Fade(bg,0.5f),false);DrawButtonResponse(state,active);
    Color ink=icon==UI_TRASH?DangerInk():active&&!PixelTheme()?AppTheme.border:AppTheme.text;
    if(!enabled)ink=Fade(ink,0.5f);
    Vector2 center={r.x+(label&&*label?23:r.width/2),r.y+r.height/2};
    int index=iconIndex>=0?iconIndex:selected_index;
    if(star&&index>=0){float pulse=StrawberryTheme()?0:starPulse[index];StarIcon(center,StrawberryTheme()?fminf(8,r.height*.23f):10+3*sinf(pulse*PI),ink,active);}
    else if(StrawberryTheme()&&iconAtlas.id){float size=fminf(34,r.height-6);if(!label||!*label)size=fminf(size,r.width-6);DrawTexturePro(iconAtlas,(Rectangle){icon*120,active?0:120,120,-120},(Rectangle){center.x-size/2,center.y-size/2,size,size},(Vector2){0},0,ink);}
    else Icon(icon,center,ink,active);
    if(label&&*label)ControlCaption(r,label,42,10,ink);

    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return ControlActivated(r,hot,enabled);
}
static bool ActionGlyphButton(Rectangle r,UiIcon icon,bool enabled,const char* label){
 bool hot=Hot(r,enabled),danger=icon==UI_TRASH;
 ButtonResponse state=ButtonFace(r,hot);
 Color face=danger?ColorLerp(surface,DangerInk(),.055f+.125f*state.hover):ColorLerp(AppTheme.border,labThemes[themeId].light?BLACK:WHITE,.14f*state.hover);
 Color ink=danger?DangerInk():AccentInk();
 face.a=enabled?control.a:control.a/2;
 ThemeButton(state.face,face,false);
 DrawButtonResponse(state,false);
 if(!enabled)ink=Fade(ink,.52f);
 bool caption=label&&*label;
 Icon(icon,(Vector2){r.x+(caption?23:r.width/2),r.y+r.height/2},ink,false);
 if(caption)ControlCaption(r,label,42,10,ink);
 if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
 return ControlActivated(r,hot,enabled);
}

// Draw a bounded number of lines, preserving UTF-8 boundaries when truncating.
static int TextLines(const char* text,int x,int y,int width,int size,int maxLines,Color ink){
    const char* p=text;int row=0;
    while(*p&&row<maxLines){
        char line[1024]="";int n=0,lastSpace=-1;
        while(p[n]&&p[n]!='\n'&&n<1000){
            int bytes=1;unsigned char c=p[n];if(c>=0xc0)bytes=c<0xe0?2:c<0xf0?3:4;
            if(n+bytes>=1000)break;
            memcpy(line+n,p+n,bytes);line[n+bytes]=0;
            if(UiMeasure(line,size)>width){line[n]=0;break;}
            if(p[n]==' ')lastSpace=n;
            n+=bytes;
        }
        if(!n){int bytes=0;GetCodepointNext(p,&bytes);n=bytes>0?bytes:1;}
        if(p[n]&&p[n]!='\n'&&lastSpace>0)n=lastSpace;
        memcpy(line,p,n);line[n]=0;
        const char* next=p+n;while(*next==' '||*next=='\n')next++;
        if(row==maxLines-1&&*next){
            while(n>0&&UiMeasure(TextFormat("%s...",line),size)>width){do{n--;}while(n>0&&((unsigned char)line[n]&0xc0)==0x80);line[n]=0;}
            strcat(line,"...");
        }
        UiText(line,x,y+row*(size+7),size,ink);row++;p=next;
    }
    return row*(size+7);
}
static void ClippedText(const char* text,Rectangle r,int size,Color color){TextLines(text,r.x,r.y,r.width,size,1,color);}
static const char* TypeLabel(int i){const char* type=lab_type(i);return !strcmp(type,"scene")?lab_tr("Scena"):!strcmp(type,"video")?lab_tr("Video"):!strcmp(type,"web")?lab_tr("Web"):!strcmp(type,"preset")?lab_tr("Preset"):!strcmp(type,"image")?lab_tr("Immagine"):lab_tr("Non disponibile");}
static const char* ResolutionLabel(int i){return lab_width(i)>0?TextFormat("%d × %d",lab_width(i),lab_height(i)):lab_tr("Risoluzione da verificare");}
static void Cover(Texture2D t,Rectangle r,bool contain){
    if(!t.id)return;
    float aspect=(float)t.width/t.height;
    Rectangle source={0,0,t.width,t.height};
    if(contain){
        Rectangle dst=r;if(r.width/r.height>aspect){dst.width=r.height*aspect;dst.x+=(r.width-dst.width)/2;}else{dst.height=r.width/aspect;dst.y+=(r.height-dst.height)/2;}
        DrawTexturePro(t,source,dst,(Vector2){0},0,WHITE);
    }else{
        if(aspect>r.width/r.height){source.width=t.height*r.width/r.height;source.x=(t.width-source.width)/2;}else{source.height=t.width*r.height/r.width;source.y=(t.height-source.height)/2;}
        DrawTexturePro(t,source,r,(Vector2){0},0,WHITE);
    }
}
static bool favoritesOnly=false;
static int libraryReveal=-1;
static Rectangle headerFavorites;
#include "ui_feedback.h"
#include "gallery_ui.h"
static Rectangle shortcutSuper;
static bool includeSuper;
static void SetRecording(bool enabled){
    includeSuper=false;
    if(enabled){if(lab_record_shortcut(1))recordingKey=true;}
    else {if(recordingKey)notice[0]=0;lab_record_shortcut(0);recordingKey=false;}
}
#include "library_views.h"
static void SelectItem(int index,int visibleIndex){
    if(LibraryView()!=CLASSIC){LibraryCandidate(index);libraryReveal=index;return;}
    (void)visibleIndex;selected_index=index;g_hoveredIndex=index;detailOpen=true;detailScroll=detailScrollDraw=0;isSearching=false;variantOpen=false;
    if(!uiSmoke||getenv("WALLPAPER_LAB_TEST_APPLY"))applying=lab_select(index);
}
static void WorkshopEnter(int previous,int next);
static void ChangePage(int next){WorkshopEnter(page,next);page=next;isSearching=false;displayDragging=-1;SetRecording(false);settingsScroll=settingsScrollDraw=0;g_scroll=(Vector2){0};g_smoothScrollY=0;}
static const char* KeyName(int key){
    if(key>=KEY_A&&key<=KEY_Z)return TextFormat("%c",key);
    if(key>=KEY_ZERO&&key<=KEY_NINE)return TextFormat("%c",key);
    if(key>=KEY_F1&&key<=KEY_F12)return TextFormat("F%d",key-KEY_F1+1);
    switch(key){case KEY_TAB:return "Tab";case KEY_SPACE:return "space";case KEY_RIGHT:return "Right";case KEY_LEFT:return "Left";case KEY_UP:return "Up";case KEY_DOWN:return "Down";case KEY_PAGE_UP:return "Page_Up";case KEY_PAGE_DOWN:return "Page_Down";case KEY_HOME:return "Home";case KEY_END:return "End";default:return NULL;}
}
static void RecordShortcut(void){
    KeyModifiers mods;
    int key;
    while((key=GetKeyPressedWithModifiers(&mods))>0){
        if(key==KEY_ESCAPE){SetRecording(false);return;}
        const char* name=KeyName(key);if(!name)continue;
        if(!includeSuper&&!mods.super&&!mods.control&&!mods.alt&&!mods.shift){
            snprintf(notice,sizeof(notice),"Usa Ctrl, Alt, Shift o Super con un tasto.");continue;
        }
        char combo[128];
        snprintf(combo,sizeof(combo),"%s%s%s%s%s",includeSuper||mods.super?"SUPER+":"",
            mods.control?"CTRL+":"",mods.alt?"ALT+":"",mods.shift?"SHIFT+":"",name);
        SetRecording(false);if(lab_set_shortcut(combo,1))snprintf(notice,sizeof(notice),"Shortcut attivo: %s",lab_shortcut());
        else Notify(lab_error(),UNDO_NONE,true);
        return;
    }
}
#include "text_edit.h"
static TextEdit searchEdit;
static void FocusSearch(bool select){choiceOpen=-1;isSearching=true;EditFocus(&searchEdit,searchBuffer,select);}
static float ShortcutInline(float x,float y,float available);
static float CompactGlyphWidth(const char* label);
#include "settings_ui.h"
// Shared inspector controls route edits to the active workspace only.
static bool wallpaperLogin=false;
static float WallpaperAdjust(int i,const char* key){return wallpaperLogin?lab_login_image(key):lab_adjust(i,key);}
static void WallpaperAdjustSet(int i,const char* key,float value,int commit){if(wallpaperLogin)lab_login_image_set(key,value);else lab_adjust_set(i,key,value,commit);}
static int ImageControls(int,int,int,int);
static int PlacementControls(int,int,int,int);
static void PlacementSync(int);
static const char* ResolutionLabel(int);
static bool InspectorSection(int,int,int*,int,const char*);
static int ActiveResolutionCodes(int*);
static void FiltersPanel(Rectangle);
#include "color_picker.h"
static bool RenderResolutionChoice(int item,bool login,int x,int* y,int w){
    const char* labels[64];int selected=0;
    int scope=login?2:item>=0;
    bool changed=false;
    for(int ratios=1;ratios>=0;--ratios){
        int count=lab_render_sizes(item,login,ratios,labels,64,&selected);
        if(!count)break;
        int id=ratios?128+scope:login?131:124+scope;
        int next=Choice(id,x,y,w,ratios?lab_tr("Formato dello schermo"):lab_tr("Risoluzione interna"),labels,count,selected);
        if(next!=selected&&lab_set_render_size(item,login,ratios,next))changed=true;
    }
    return changed;
}
#include "integrations_ui.h"
#include "navigation_ui.h"
#include "login_ui.h"
#include "resolution_picker.h"
#include "display_editor.h"
#include "transition_ui.h"
static Rectangle generalFontCheck;
static void AppearanceFonts(int x,int* y,int w){
 const char* suggested[3];int count=LabSuggestedFonts(lab_option("ui_design"),suggested),selected=0;
 for(int i=0;i<count;i++)if(!strcmp(suggested[i],lab_theme_font()))selected=i;
 int chosen=Choice(33,x,y,w,lab_tr("Font suggeriti dal tema"),suggested,count,selected);if(chosen!=selected)SettingResult(lab_set_theme_font(suggested[chosen]));
 const char* fonts[128];for(int i=0;i<lab_font_count();i++)fonts[i]=i?lab_font_name(i):lab_tr("Predefinito");
 int top=*y;bool enabled=lab_option("general_font_enabled");choiceReserve=64;choiceEnabled=enabled;
 chosen=Choice(35,x,y,w,lab_tr("Font generali"),fonts,lab_font_count(),lab_font_selected());choiceReserve=0;choiceEnabled=true;
 if(chosen!=lab_font_selected())SettingResult(lab_set_font(chosen));
 generalFontCheck=(Rectangle){x+w-60,top,60,34};
 UiHint(generalFontCheck,Hot(generalFontCheck,!applying),lab_tr("Font generali"));
 if(SwitchToggle(generalFontCheck,"",enabled)!=enabled)SaveUiOption("general_font_enabled",!enabled);
 fontControl=choiceControls[35];fontMenu=choiceOpen==33||choiceOpen==35;
}
static float opacityDraft=0;static Rectangle backgroundPick,backgroundClear;
#include "settings_navigation.h"
static void SettingsBody(Rectangle area){
    if(!settingsOpen)ThemePanel(area,.03f,12,surface);
    int x=area.x+14,y=area.y+16;
    const char* tabs[]={lab_tr("Display"),lab_tr("Riproduzione"),lab_tr("Carousel"),lab_tr("Aspetto"),lab_tr("Generali"),"Workshop",lab_tr("Librerie"),lab_tr("Integrazioni"),lab_tr("Altre informazioni")};
    int rail=178;
    SettingsNavigation((Rectangle){x,y,rail,area.height-32},tabs);
    int divider=x+rail+14;
    DrawLine(divider,area.y,divider,area.y+area.height,lineColor);
    if(settingsTab==3&&area.height>560)PalettePrint((Rectangle){x+4,area.y+area.height-104,rail-8,84});
    x=divider+24;
    int w=area.x+area.width-24-x;
    Rectangle body={x,y-3,w+14,area.height-24};
    Rectangle saved=inputClip;inputClip=body;
    if(!choiceWheel&&displayDragging<0&&Hot(body,true))settingsScroll=Clamp(settingsScroll-ScrollInput(body)*48,0,fmaxf(0,settingsExtent-body.height));
    choiceWheel=false;
    settingsScrollDraw=SmoothScroll(settingsScrollDraw,settingsScroll);BeginScissorMode(body.x,body.y,body.width,body.height);y=body.y+6-settingsScrollDraw;
    if(settingsTab>=1&&settingsTab<=4){
        UiText(tabs[settingsTab],x,y,21,AppTheme.text);y+=38;
    }
    if(settingsTab==8)AboutSettings(x,&y,w);
    else if(settingsTab==0)y+=DisplayEditor(x,y,w);
    else if(settingsTab==1){
        int light=lab_option("lightweight");
        int energy=BoolChoice(120,x,&y,w,lab_tr("Risparmio GPU"),light);
        if(energy!=light && SaveUiOption("lightweight",energy))light=energy;
        y+=TextLines(lab_tr("Fino a 30 FPS, senza particelle, transizioni o effetti reattivi."),x,y,w,13,3,muted)+10;
        if(light)y+=TextLines(TextFormat(lab_tr("Su Hyprland, se la pausa è attiva, lo sfondo si ferma quando le finestre coprono almeno l’%s dello schermo."),"85%"),x,y,w,13,4,muted)+10;
        if(lab_mode()==2 && lab_monitor_count()>1){
            const char* outputs[32];int count=lab_monitor_count()<32?lab_monitor_count():32;
            for(int n=0;n<count;n++)outputs[n]=lab_monitor(n);
            int screen=lab_screen(),dest=Choice(126,x,&y,w,lab_tr("Display di destinazione"),outputs,count,screen);
            if(dest!=screen)lab_set_screen(dest);
        }
        RenderResolutionChoice(-1,false,x,&y,w);
        const char* scales[]={"100%","75%","50%"};
        int scale=lab_option("render_scale"),index=scale==50?2:scale==75?1:0;
        int target=Choice(121,x,&y,w,lab_tr("Scala"),scales,3,index);
        if(index!=target)SaveUiOption("render_scale",target==2?50:target==1?75:100);
        const char* backends[]={lab_tr("Motore integrato"),"awww"};int backend=lab_option("wallpaper_backend"),chosen=Choice(82,x,&y,w,lab_tr("Motore per immagini locali"),backends,2,backend);if(chosen!=backend)SaveUiOption("wallpaper_backend",chosen);
        if(Button((Rectangle){x,y,w,34},lab_tr("Importa da Caelestia CLI"),false,!applying)){if(!lab_import_awww())snprintf(notice,sizeof(notice),"%s",lab_error());}y+=43;
        if(lab_option("wallpaper_backend")==1){
            y+=TextLines(lab_tr("awww gestisce immagini e GIF locali; video e scene usano il motore integrato."),x,y,w,13,4,muted)+12;
            if(*lab_wallpaper_post_hook()){
                y+=TextLines(lab_tr("Il comando verrà eseguito con i tuoi permessi."),x,y,w,14,4,DangerInk())+4;
                y+=TextLines(lab_wallpaper_post_hook(),x,y,w,13,4096,AppTheme.text)+10;
                int enabled=lab_option("wallpaper_post_hook_enabled"),value=BoolChoice(85,x,&y,w,lab_tr("Post-hook importato"),enabled);if(value!=enabled)SaveUiOption("wallpaper_post_hook_enabled",value);if(enabled&&!lab_wallpaper_post_hook_ok()){y+=TextLines(lab_tr("Operazione non riuscita. Dettagli nel registro."),x,y,w,12,3,muted)+4;y+=TextLines("post-hook.log",x,y,w,12,1,muted)+12;}}
        }
        const char* names[]={"5 FPS","10 FPS","15 FPS","30 FPS","60 FPS","90 FPS","120 FPS"};int values[]={5,10,15,30,60,90,120},at=4;for(int i=0;i<7;i++)if(lab_option("fps")==values[i])at=i;
        int next=Choice(10,x,&y,w,lab_tr("Fotogrammi al secondo"),names,7,at);if(next!=at)SaveUiOption("fps",values[next]);
        const char* pauseNames[]={lab_tr("Continua a riprodurre"),lab_tr("Pausa a schermo intero"),lab_tr("Pausa solo se attivo")};int pause=lab_option("fullscreen_policy");next=Choice(16,x,&y,w,lab_tr("App a schermo intero"),pauseNames,3,pause);if(next!=pause)SaveUiOption("fullscreen_policy",next);
        if(lab_gpu_count()>1){const char* gpus[9]={lab_tr("Automatica")};int count=1;for(int i=0;i<lab_gpu_count()&&count<9;i++)gpus[count++]=lab_gpu_name(i);int gpu=lab_gpu_selected();next=Choice(17,x,&y,w,lab_tr("GPU di rendering"),gpus,count,gpu);if(next!=gpu)lab_set_gpu(next);}
        const char* keys[]={"muted","disable_audio_processing","disable_mouse","disable_parallax","disable_particles"};
        const char* labels[]={lab_tr("Audio dello sfondo"),lab_tr("Reazione alla musica"),lab_tr("Interazione con il mouse"),lab_tr("Parallasse"),lab_tr("Particelle")};
        for(int i=0;i<5;i++){
            choiceEnabled=!light || i==0;
            int current=choiceEnabled && !lab_option(keys[i]);
            int value=BoolChoice(11+i,x,&y,w,labels[i],current);
            if(current!=value)SaveUiOption(keys[i],!value);
        }
        choiceEnabled=true;
        y+=12+TextLines(lab_tr("Consensi al prossimo avvio dello sfondo"),x,y+6,w,16,3,AppTheme.text);
        int metadata=lab_option("media_metadata");
        int allow=BoolChoice(132,x,&y,w,lab_tr("Condividi il brano in ascolto con le scene"),metadata);
        if(allow!=metadata)SaveUiOption("media_metadata",allow);
        int web=lab_option("web_network");
        allow=BoolChoice(133,x,&y,w,lab_tr("Consenti risorse HTTPS agli sfondi Web"),web);
        if(allow!=web)SaveUiOption("web_network",allow);
    }else if(settingsTab==2){
        TransitionControls(x,&y,w,false);y+=20;
        if(lab_option("wallpaper_backend")==1){
            SettingSlider(129,x,&y,w,lab_tr("Passo della transizione"),"awww_step",1,100,"");
            SettingSlider(130,x,&y,w,lab_tr("Durata della transizione"),"awww_duration",100,10000," ms");y+=12;
        }
        UiText(lab_tr("Shortcut del carousel"),x,y,18,AppTheme.text);y+=30;ShortcutInline(x,y,w);y+=50;
        int current=lab_shortcut_enabled();int value=BoolChoice(21,x,&y,w,lab_tr("Shortcut attivo"),current);if(value!=current)SettingResult(lab_set_shortcut(lab_shortcut(),value));
        current=lab_option("carousel_persistent");value=BoolChoice(86,x,&y,w,lab_tr("Mantieni aperto il carousel"),current);if(value!=current)SaveUiOption("carousel_persistent",value);
        y+=TextLines(lab_tr("Frecce / Tab · Invio per applicare · Esc per annullare"),x,y+8,w,12,3,muted)+16;
    }else if(settingsTab==3){
        ChooseLibraryView(x,&y,w);
        int design=lab_option("ui_design");int value=Choice(38,x,&y,w,lab_tr("Temi"),labDesignNames,LAB_DESIGN_COUNT,design);if(value!=design)SaveUiOption("ui_design",value);
        AppearanceFonts(x,&y,w);
        const char* palettes[LAB_THEME_COUNT];int ids[LAB_THEME_COUNT],count=0,selected=0;
        for(int i=0;i<LAB_THEME_COUNT;i++)if(labThemes[i].collection==lab_option("ui_design")){ids[count]=i;palettes[count]=labThemes[i].name;if(i==lab_option("ui_theme"))selected=count;count++;}
        value=Choice(30,x,&y,w,lab_tr("Palette di colori"),palettes,count,selected);if(value!=selected)SaveUiOption("ui_theme",ids[value]);
        int backgroundTop=y,cw=fminf(292,w*.6f),bx=x+w-cw;bool custom=*lab_app_background();
        const char* cyberBackgrounds[]={"Neon District","Afterlife Alley","Binary Rain","Edge Signal",lab_tr("Carica dal PC")};
        const char* berryBackgrounds[]={"Strawberry Gingham","Ribbon Atelier","Strawberry Garden","Tea Party Lace",lab_tr("Carica dal PC")};
        const char* defaultBackgrounds[]={"Quiet Gradient","Blueprint","Contour","Night Dots",lab_tr("Carica dal PC")};
        const char* pixelBackgrounds[]={"Neon Arcade","Candy Quest","Coin-op Club","Star Dream",lab_tr("Carica dal PC")};
        TextLines(lab_tr("Sfondo dell’app"),x,y+8,fmaxf(60,w-cw-108),13,2,AppTheme.text);
        int bg=custom?4:lab_option("app_background_preset"),next=Choice(39,bx,&y,cw,"",CyberTheme()?cyberBackgrounds:PixelTheme()?pixelBackgrounds:DefaultTheme()?defaultBackgrounds:berryBackgrounds,5,bg);
        if(next!=bg){if(next==4)lab_files_start(3);else SaveUiOption("app_background_preset",next);}
        DrawBackgroundPreview((Rectangle){bx-96,backgroundTop,84,73});
        backgroundPick=(Rectangle){bx,y,cw/2-4,34};backgroundClear=(Rectangle){bx+cw/2+4,y,cw/2-4,34};
        if(Button(backgroundPick,lab_tr("Carica dal PC"),false,!applying&&!lab_files_busy()))lab_files_start(3);
        if(Button(backgroundClear,lab_tr("Ripristina tema"),false,!applying&&(custom||lab_option("app_background_preset"))))SettingResult(lab_clear_app_background());y+=43;
        if(uiSliderDrag!=0)opacityDraft=lab_option("window_transparency")/100.f;
        if(EntrySlider(x,&y,w,lab_tr("Trasparenza della UI"),&opacityDraft))SaveUiOption("window_transparency",roundf(opacityDraft*100));
        y+=TextLines(lab_tr("0% · opaca · immagini e scene restano opache"),x,y,w,12,2,muted)+14;
        int current;
        const char* densities[]={lab_tr("Comodo"),lab_tr("Compatto"),lab_tr("Ampia")};current=lab_option("layout_density");value=Choice(32,x,&y,w,lab_tr("Densità"),densities,3,current);if(current!=value)SaveUiOption("layout_density",value);
        const char* weights[]={lab_tr("Medio"),lab_tr("Semigrassetto"),lab_tr("Grassetto")};current=lab_option("font_weight");value=Choice(34,x,&y,w,lab_tr("Peso del testo"),weights,3,current);if(current!=value)SaveUiOption("font_weight",value);
        y+=TextLines(lab_tr("Il colore dello switcher si configura separatamente."),x,y+8,w,14,3,muted)+22;
    }else if(settingsTab==4){
        const char* languages[32];for(int i=0;i<lab_language_count();i++)languages[i]=lab_language_name(i);int current=lab_option("language");languageControl=(Rectangle){x+w-fminf(292,w*.6f),y,fminf(292,w*.6f),34};int value=Choice(40,x,&y,w,lab_tr("Lingua"),languages,lab_language_count(),current);languageMenu=choiceOpen==40;if(current!=value)SaveUiOption("language",value);
        current=lab_autostart();
        value=BoolChoice(122,x,&y,w,lab_tr("Ripristina lo sfondo all’accesso"),current);
        if(current!=value){
            startupError[0]=0;
            if(!SettingResult(lab_set_autostart(value)))snprintf(startupError,sizeof(startupError),"%s",lab_error());
        }
        if(*startupError)y+=TextLines(startupError,x,y,w,13,5,DangerInk())+10;
        else y+=TextLines(lab_tr("Avvia solo lo sfondo, senza aprire la libreria."),x,y,w,13,3,muted)+10;
        current=lab_option("simple_ui");
        value=BoolChoice(123,x,&y,w,lab_tr("Interfaccia leggera"),current);
        if(current!=value)SaveUiOption("simple_ui",value);
        y+=TextLines(lab_tr("Sfondo uniforme, miniature statiche e meno animazioni."),x,y,w,13,3,muted)+8;
        choiceEnabled=!lab_option("simple_ui");
        current=lab_option("reduce_motion");value=BoolChoice(41,x,&y,w,lab_tr("Riduci animazioni"),current);if(current!=value)SaveUiOption("reduce_motion",value);
        choiceEnabled=true;
        const char* logic[]={lab_tr("Tutti i criteri (AND)"),lab_tr("Almeno un criterio (OR)")};current=lab_option("filter_any");value=Choice(42,x,&y,w,lab_tr("Filtri della libreria"),logic,2,current);if(current!=value)SaveUiOption("filter_any",value);
        y+=TextLines("Ctrl + L",x,y+12,w,15,2,muted)+12;
        y+=TextLines(lab_tr("Cerca subito · Ctrl+A seleziona · Ctrl+C copia · Ctrl+V incolla"),x,y,w,14,3,muted)+24;
    }else if(settingsTab==6){
        UiText(lab_tr("Librerie e file locali"),x,y,19,AppTheme.text);y+=32;
        y+=TextLines(lab_tr("Importa immagini e video. Gli originali restano al loro posto."),x,y,w,13,3,muted)+14;
        if(ActionGlyphButton((Rectangle){x,y,w,34},UI_IMPORT,!applying&&!lab_files_busy(),lab_tr("Importa file")))lab_files_start(0);y+=49;
        for(int local=0;local<2;local++){UiText(lab_tr(local?"Sfondi locali":"Steam Workshop"),x,y,15,AppTheme.text);y+=25;y+=TextLines(lab_library_path(local),x,y,w,12,3,muted)+10;if(Button((Rectangle){x,y,w,32},lab_tr("Scegli cartella"),false,!applying&&!lab_files_busy()))lab_files_start(local?2:1);y+=48;}
        y+=TextLines(lab_tr("Cambiare cartella non sposta né elimina i file esistenti."),x,y,w,12,3,muted)+16;
    }else if(settingsTab==7){
        UiText(lab_tr("Integrazioni"),x,y,20,AppTheme.text);y+=38;
        int current=lab_option("caelestia_enabled"),value=BoolChoice(73,x,&y,w,"Caelestia",current);
        if(current!=value)SaveUiOption("caelestia_enabled",value);
        y+=TextLines(lab_tr("Colori dal wallpaper"),x,y,w,13,3,muted)+24;
        bool enabled=lab_login_enabled();choiceEnabled=!lab_login_busy();int enabledNext=BoolChoice(88,x,&y,w,lab_tr("Schermata di accesso"),enabled);choiceEnabled=true;
        if(enabledNext!=enabled)lab_login_enable(enabledNext);
        y+=TextLines(lab_tr("Wallpaper Lab permette anche di personalizzare la schermata di accesso. Attiva questa funzione per aprire l’editor nativo."),x,y,w,13,5,muted)+18;
        if(enabledNext){
            y+=TextLines(lab_tr("greetd avvia la schermata di accesso e gestisce l’autenticazione. greetd-agreety permette di accedere in modalità testuale se la grafica non parte."),x,y,w,13,8,muted)+10;
            if(lab_login_dependencies_missing()){
                y+=TextLines(lab_tr("L’installazione richiede i permessi di amministratore. Il login cambia solo dopo aver premuto Applica al prossimo avvio."),x,y,w,13,7,muted)+10;
                if(Button((Rectangle){x,y,w,38},lab_tr("Installa greetd e greetd-agreety"),false,!lab_login_busy()))lab_login_install_dependencies();
                y+=50;
            }else{
                UiText(TextFormat("%s","✓  greetd  ·  greetd-agreety"),x,y,13,AppTheme.border);y+=30;
            }
        }
        if(lab_login_busy()||*lab_login_notice())y+=TextLines(lab_tr(lab_login_busy()?"Attendi la fine del caricamento":lab_login_notice()),x,y,w,12,3,muted)+12;

    }else{
        UiText("Steam Workshop",x,y,22,AppTheme.text);y+=40;
        y+=TextLines(lab_tr("I download usano Steam e restano sottoscritti per ricevere gli aggiornamenti. La libreria si aggiorna al termine."),x,y,w,15,5,muted)+24;
        int current=lab_option("workshop_mature"),value=BoolChoice(50,x,&y,w,lab_tr("Contenuti per adulti"),current);if(current!=value)SaveUiOption("workshop_mature",value);
        y+=TextLines(lab_tr("Steam deve essere aperto con un account che possiede Wallpaper Engine."),x,y+10,w,14,3,muted)+22;
    }
    settingsExtent=fmaxf(250,y+settingsScrollDraw-body.y+20);PageEntrance(body,settingsTab,true);EndScissorMode();inputClip=saved;
    settingsScroll=Clamp(settingsScroll,0,fmaxf(0,settingsExtent-body.height));
    if(settingsExtent>body.height){float height=fmaxf(24,body.height*body.height/settingsExtent);DrawRectangleRounded((Rectangle){body.x+body.width-3,body.y+settingsScrollDraw/(settingsExtent-body.height)*(body.height-height),3,height},1,8,muted);}
}
static int ActiveResolutionCodes(int* codes){int n=0;for(int i=1;i<64;i++)if(selectedResolutions[i])codes[n++]=i;return n;}
#include "library_query.h"
static void FiltersPanel(Rectangle area){
 DrawRectangleRec(area,surface);Rectangle old=inputClip;inputClip=area;if(Hot(area,true))filterScroll=fmaxf(0,filterScroll-ScrollInput(area)*48);filterScrollDraw=SmoothScroll(filterScrollDraw,filterScroll);BeginScissorMode(area.x,area.y,area.width,area.height);int x=area.x+16,y=area.y+18-filterScrollDraw,w=area.width-32;
 UiText(lab_tr("Filtri"),x,y,20,AppTheme.text);y+=36;
 if(Button((Rectangle){x,y,w,32},lab_tr("Azzera filtri"),false,true)){favoritesOnly=false;filterType=filterAudio=filterSource=0;memset(selectedResolutions,0,sizeof(selectedResolutions));memset(wholeResGroups,0,sizeof(wholeResGroups));}y+=44;
 if(page==0)favoritesOnly=BoolChoice(134,x,&y,w,lab_tr("Preferiti"),favoritesOnly);
 const char* logic[]={lab_tr("Tutti i criteri (AND)"),lab_tr("Almeno un criterio (OR)")};int at=lab_option("filter_any"),next=Choice(54,x,&y,w,"AND / OR",logic,2,at);if(next!=at)lab_set_option("filter_any",next);
 const char* sources[]={lab_tr("Tutti"),"Steam",lab_tr("Locale")};filterSource=Choice(58,x,&y,w,FilterLabel(x,&y,w,lab_tr("Origine")),sources,3,filterSource);
 const char* types[]={lab_tr("Tutti"),lab_tr("Scene"),lab_tr("Video"),lab_tr("Web"),lab_tr("Preset"),lab_tr("Immagine")};filterType=Choice(51,x,&y,w,FilterLabel(x,&y,w,lab_tr("Tipo di sfondo")),types,6,filterType);
 const char* audio[]={lab_tr("Tutti"),lab_tr("Reattivi"),lab_tr("Non reattivi"),lab_tr("Da verificare")};filterAudio=Choice(52,x,&y,w,FilterLabel(x,&y,w,lab_tr("Audio")),audio,4,filterAudio);y+=14;
 UiText(lab_tr("Risoluzioni"),x,y,18,AppTheme.text);y+=30;
 const char* labels[64];int codes[64],groups[64],count=0;bool selected[64];for(int n=0;n<lab_resolution_count();n++){int code=lab_resolution_code(n);if(code>0&&code<64){codes[count]=code;groups[count]=lab_resolution_group(n);labels[count]=lab_resolution_label(n);selected[count]=selectedResolutions[code];count++;}}
 ResolutionPicker(x,&y,w,labels,groups,selected,count,wholeResGroups);for(int n=0;n<count;n++)selectedResolutions[codes[n]]=selected[n];float total=y+filterScrollDraw-area.y+20;filterScroll=Clamp(filterScroll,0,fmaxf(0,total-area.height));EndScissorMode();inputClip=old;
 if(total>area.height){float h=fmaxf(20,area.height*area.height/total);DrawRectangle(area.x+area.width-4,area.y+filterScrollDraw/(total-area.height)*(area.height-h),3,h,muted);}
}
static int PageFooter(Rectangle area,int current,int pages,bool busy){
 int y=area.y+area.height-40;
 DrawRectangle(area.x,y-8,area.width,48,AppTheme.bg);
 DrawLine(area.x,y-8,area.x+area.width,y-8,lineColor);
 Rectangle left={area.x+12,y,32,32},right={area.x+area.width-44,y,32,32};int change=0;
 if(GlyphButton(left,UI_LEFT,false,!busy&&current>1,""))change=-1;
 if(GlyphButton(right,UI_RIGHT,false,!busy&&current<pages,""))change=1;
 int per=lab_option("page_size"),at=per==50?0:per==200?2:1;char labels[3][80];const char* options[3];for(int n=0;n<3;n++){snprintf(labels[n],80,area.width<420?"%d":"%d %s",n==0?50:n==1?100:200,lab_tr("per pagina"));options[n]=labels[n];}
 int cy=y;int fw=area.width<420?88:fminf(260,UiMeasure(labels[2],15)+56),cx=area.x+area.width-52-fw;int v=Choice(57,cx,&cy,fw,"",options,3,at);if(v!=at){lab_set_option("page_size",v==0?50:v==1?100:200);change=2;}
 const char* label=area.width<470?TextFormat("%d / %d",current,pages):TextFormat(lab_tr("Pagina %d di %d"),current,pages);UiText(label,area.x+54,y+9,13,muted);return change;
}
static float CompactGlyphWidth(const char* label){return UiMeasure(label,15)+54;}
static float ShortcutInline(float x,float y,float available){
    const char* label=recordingKey?lab_tr("Inserisci shortcut"):lab_tr("Shortcut");
    float width=fminf(CompactGlyphWidth(label),available-86);
    shortcutControl=(Rectangle){x,y,width,36};Color old=AppTheme.border;if(recordingKey)AppTheme.border=(Color){113,223,158,255};
    if(recordingKey)ThemePanel((Rectangle){x,y,width,36},.22f,8,(Color){26,89,55,255});
    if(GlyphButton((Rectangle){x,y,width,36},UI_KEY,recordingKey,!applying,label)){SetRecording(!recordingKey);isSearching=false;notice[0]=0;}
    if(recordingKey){DrawRectangleRoundedLinesEx((Rectangle){x,y,width,36},.22f,8,1.5f,AppTheme.border);}
    AppTheme.border=old;
    shortcutSuper=(Rectangle){x+width+8,y,78,36};
    if(recordingKey){
        // A compositor may consume Super before it reaches the application.
        UiHint(shortcutSuper,Hot(shortcutSuper,true),lab_tr(includeSuper?"Rimuovi Super dalla combinazione":"Aggiungi Super alla combinazione"));
        if(Button(shortcutSuper,"Super",includeSuper,true))includeSuper=!includeSuper;
    }else TextLines(lab_shortcut(),x+width+12,y+9,fmaxf(40,available-width-12),14,2,muted);
    return width;
}
static void SwitcherBar(int sw){
    int y=178,w=(sw-326)/2;
    DrawRectangle(0,155,sw,80,surface);
    DrawLine(24,155,sw-24,155,lineColor);
    TransitionControls(24,&y,w,true);
    ShortcutInline(sw-252,177,232);

}
static float WorkshopSearchWidth(Rectangle r){return fminf(r.width*.45f,fmaxf(78,UiMeasure(lab_tr("Cerca"),15)+32));}
static void SearchBar(Rectangle r){
    bool hot=Hot(r,!applying);
    ThemePanel(r,.27f,12,surface);
    if(hot||isSearching)ButtonFeedback(r,true,false,isSearching);
    Icon(UI_SEARCH,(Vector2){r.x+22,r.y+r.height/2},isSearching?AppTheme.border:muted,false);
    if(hot&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))FocusSearch(false);
    if(hot)SetMouseCursor(MOUSE_CURSOR_IBEAM);
    int end=r.x+r.width-(page==3?WorkshopSearchWidth(r)+13:6);
    if(searchBufferCount||isSearching){
        EditDraw(&searchEdit,searchBuffer,(Rectangle){r.x+42,r.y+5,end-r.x-80,r.height-10},16,isSearching);
    }else{
        bool showKey=end-r.x>360;
        ClippedText(lab_tr("Cerca uno sfondo..."),(Rectangle){r.x+42,r.y+13,end-r.x-(showKey?120:50),22},16,muted);
        if(showKey){
            Rectangle key={end-64,r.y+11,58,24};
            DrawRectangleRounded(key,.4f,8,control);
            UiText("Ctrl + L",key.x+(key.width-UiMeasure("Ctrl + L",12))/2,key.y+5,12,muted);
        }
    }
    if(searchBufferCount&&GlyphButton((Rectangle){end-30,r.y+8,30,30},UI_CLOSE,false,true,"")){
        searchBufferCount=0;searchBuffer[0]=0;g_scroll.y=0;
    }
}
#include "workshop_ui.h"
static void Header(int sw,int top){
    DrawRectangle(0,0,sw,top,AppTheme.bg);
    Masthead(sw);
    const char* title=page==5?lab_tr("Schermata di accesso"):page==4?lab_tr("Integrazioni"):
        page==0?lab_tr("Libreria"):page==1?lab_tr("Carousel"):page==3?"Workshop":lab_tr("Impostazioni");
    int heading=PixelTheme()?25:30;
    UiText(title,24,ManagementPage()?101:89,heading,AppTheme.text);
    if(!ManagementPage()){
        int total=page==3?(int)lab_ws_number(-1,"total"):libraryTotal;
        UiText(total==1?lab_tr("1 sfondo"):TextFormat(lab_tr("%d sfondi"),total),25,128,14,muted);
        const char* importLabel=lab_tr("Importa file");
        float importWidth=CompactGlyphWidth(importLabel)+8;
        if(importWidth>sw*.21f){importWidth=44;importLabel="";}
        float right=sw-24;
        headerImport=(Rectangle){0};
        if(page!=3){
            headerImport=(Rectangle){right-importWidth,94,importWidth,46};
            if(ActionGlyphButton(headerImport,UI_IMPORT,!applying&&!scanning&&!lab_files_busy(),importLabel))lab_files_start(0);
            right-=importWidth+12;
        }
        Rectangle display={right-44,94,44,46},refresh={right-96,94,44,46},filter={right-148,94,44,46};
        float searchEnd=filter.x-12;
        float left=44+UiMeasure(title,heading);
        float start=fmaxf(left+24,searchEnd-510);
        headerFavorites=(Rectangle){0};
        if(LibraryView()!=CLASSIC){
            // Reserve a compact star before growing the search field. The
            // filter must remain reachable even when it hides every result.
            start=fmaxf(start,left+54);
            float space=start-left-12;
            const char* label=lab_tr("Preferiti");
            float full=CompactGlyphWidth(label);
            headerFavorites=(Rectangle){left,97,space>=full?full:42,40};
            if(GlyphButton(headerFavorites,UI_STAR,favoritesOnly,true,space>=full?label:""))favoritesOnly=!favoritesOnly;
            UiHint(headerFavorites,Hot(headerFavorites,true),lab_tr(favoritesOnly?"Mostra tutti gli sfondi":"Mostra solo i preferiti"));
        }
        Rectangle search={start,94,searchEnd-start,46};
        SearchBar(search);
        headerFilter=filter;headerRefresh=refresh;headerDisplay=display;
        if(GlyphButton(filter,UI_FILTER,filtersOpen,!scanning,"")){filtersOpen=!filtersOpen;g_scroll.y=g_smoothScrollY=0;}
        headerMoon=(Rectangle){0};
        if(GlyphButton(display,UI_DISPLAY,displayPopup,!applying&&!scanning,"")){displayPopup=true;displaySelected=lab_screen();choiceOpen=-1;displayPopupScroll=displayPopupScrollDraw=0;displayDragging=-1;SetRecording(false);}
        if(GlyphButton(refresh,UI_REFRESH,scanning||(page==3&&lab_ws_number(-1,"busy")),!applying&&!scanning&&!(page==3&&lab_ws_number(-1,"busy")),"")){if(page==3)WorkshopSearch(wsPage);else StartLibraryScan();}
        if(page==3){float buttonWidth=WorkshopSearchWidth(search);wsSearchButton=(Rectangle){search.x+search.width-buttonWidth-7,99,buttonWidth,36};if(Button(wsSearchButton,lab_tr("Cerca"),true,!lab_ws_number(-1,"busy")))WorkshopSearch(1);}
        if(page==1)SwitcherBar(sw);

        if(page!=3)UiHint(headerImport,Hot(headerImport,true),lab_tr("Importa immagini o video"));
        UiHint(filter,Hot(filter,true),lab_tr("Filtri della libreria"));
        UiHint(refresh,Hot(refresh,true),page==3?lab_tr("Cerca"):lab_tr("Rileggi gli sfondi scaricati da Steam"));
        UiHint(display,Hot(display,true),lab_tr("Disposizione dei monitor"));
    }
    if(StrawberryTheme())BerryLace(0,top-11,sw);
    else if(!DefaultTheme()||page==1)DrawLine(0,top-1,sw,top-1,lineColor);
}
static void Grid(Rectangle area,int count,int* indices,float dt){
    int pad=20,gap=22;float desired=GalleryWidth();
    LibraryGridLayout layout=library_grid_layout(area.width,desired);int cols=layout.columns;float tile=layout.tile;
    float imageHeight=roundf(tile*.64f),rowHeight=imageHeight+(lab_option("layout_density")==1?96:104),maxScroll=fmaxf(0,ceilf(count/(float)cols)*rowHeight+24-area.height);
    if(Hot(area,true)){
        float wheel=ScrollInput(area);
        if(IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))masterScale=Clamp(masterScale+wheel*0.05f,0.7f,1.5f);
        else g_scroll.y=Clamp(g_scroll.y-wheel*80,0,maxScroll);
    }
    bool reduced=lab_option("reduce_motion");
    float f=reduced?1:1-expf(-dt*23);
    g_scroll.y=Clamp(g_scroll.y,0,maxScroll);float previousScroll=g_smoothScrollY;g_smoothScrollY=reduced?g_scroll.y:Lerp(g_smoothScrollY,g_scroll.y,1-expf(-dt*15));
    Rectangle saved=inputClip;inputClip=area;BeginScissorMode(area.x,area.y,area.width,area.height);
    if(!count)EmptyLibrary(area);
    int playing=lab_current();
    bool backing=GalleryBacking();
    for(int n=0;n<count;n++){
        int i=indices[n];Vector2 target={area.x+pad+(n%cols)*(tile+gap),area.y+20+(n/cols)*rowHeight-g_smoothScrollY};
        wallpapers[i].animPos.y+=previousScroll-g_smoothScrollY;
        wallpapers[i].animPos=Vector2Lerp(wallpapers[i].animPos,target,f);wallpapers[i].animSize=Vector2Lerp(wallpapers[i].animSize,(Vector2){tile,imageHeight},f);
        Rectangle r={wallpapers[i].animPos.x,wallpapers[i].animPos.y,wallpapers[i].animSize.x,wallpapers[i].animSize.y};
        libraryCards[i]=r;
        if(r.y+r.height+84<area.y||r.y>area.y+area.height)continue;
        Rectangle card={r.x,r.y,r.width,r.height+65};
        bool hot=Hot(card,true);
        float hover=UiTween(card,20,hot||ControlFocused(card),.16f);
        bool selected=detailOpen&&i==selected_index, favorite=lab_favorite(i);
        GalleryMat((Rectangle){r.x-6,r.y-6,r.width+12,r.height+89},selected,hover);
        LibraryArtwork(i,r,selected,hover);
        GalleryCaption(i,r,selected,backing);
        Rectangle fav={r.x+r.width-40,r.y+8,32,32},trash={r.x+8,r.y+8,32,32};
        bool tools=r.width>=88&&r.height>=48;
        bool favoriteClick=tools&&GalleryTool(fav,UI_STAR,favorite,starPulse[i],hover);
        bool trashClick=tools&&GalleryTool(trash,UI_TRASH,false,0,hover);
        if(playing==i)PlayingMark(r);
        bool cardHot=hot&&(!tools||(!CheckCollisionPointRec(GetMousePosition(),fav)&&!CheckCollisionPointRec(GetMousePosition(),trash)));
        bool clicked=ControlActivated(card,cardHot,true);
        if(favoriteClick)ToggleStar(i);
        else if(clicked)SelectItem(i,n);
        else if(trashClick){RequestDelete(i);isSearching=false;}
        else if(cardHot){
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))InspectWallpaper(i);
        }
    }
    EndScissorMode();inputClip=saved;
    if(maxScroll>0){
        Rectangle track={area.x+area.width-10,area.y+16,4,area.height-32};float thumb=fmaxf(36,track.height*area.height/(area.height+maxScroll));
        if(Hot((Rectangle){track.x-5,track.y,14,track.height},true)&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))g_scroll.y=Clamp((GetMouseY()-track.y-thumb/2)/(track.height-thumb),0,1)*maxScroll;
        ThemePanel(track,1,8,control);ThemePanel((Rectangle){track.x,track.y+g_smoothScrollY/maxScroll*(track.height-thumb),4,thumb},1,8,muted);
    }
}
#include "placement_editor.h"
#include "project_controls.h"
#include "wallpaper_controls.h"

static bool inspectorSections[4]={true,true,false,false};static Rectangle inspectorSectionRows[4];
static bool InspectorSection(int section,int x,int* y,int w,const char* label){
 Rectangle row={x,*y,w,32};inspectorSectionRows[section]=row;
 SectionHeading(row,label,inspectorSections[section]);
 if(Hot(row,true)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))inspectorSections[section]=!inspectorSections[section];
 *y+=inspectorSections[section]?44:40;
 return inspectorSections[section];
}
static void Inspector(Rectangle area){
    if(selected_index<0||deleted[selected_index])return;
    int i=selected_index;PlacementSync(i);float actual=fmaxf(280,area.width);
    Rectangle panel={area.x,area.y,actual,area.height};
    DrawRectangleRec(panel,surface);DrawLine(panel.x,panel.y,panel.x,panel.y+panel.height,lineColor);
    int x=panel.x+22,w=actual-44;
    ClippedText(lab_tr("Sfondo selezionato"),(Rectangle){x,panel.y+17,w-40,26},18,AppTheme.text);
    if(GlyphButton((Rectangle){panel.x+actual-50,panel.y+12,32,32},UI_CLOSE,false,true,""))detailOpen=false;
    int actions=panel.y+panel.height-108;
    Rectangle body={panel.x+1,panel.y+58,actual-2,fmaxf(75,actions-panel.y-68)};Rectangle saved=inputClip;inputClip=body;
    float previewHeight=Clamp(fminf(body.height*0.45f,w*9.f/16),100,320);
    if(Hot(body,true))detailScroll=fmaxf(0,detailScroll-ScrollInput(body)*55);
    detailScrollDraw=SmoothScroll(detailScrollDraw,detailScroll);
    BeginScissorMode(body.x,body.y,body.width,body.height);int y=body.y+4-detailScrollDraw;
    Rectangle preview={x,y,w,previewHeight};inspectorPreviewRect=preview;ThemePanel(preview,0.04f,8,control);
    if(liveItem!=i || (liveTexture.id && lab_option("simple_ui"))){if(liveTexture.id)UnloadTexture(liveTexture);liveTexture=(Texture2D){0};liveItem=i;liveLastFrame=0;}
    static unsigned char livePixels[640*360*3];int fw=0,fh=0;
    if(!lab_option("simple_ui")&&(!uiSmoke||getenv("WALLPAPER_LAB_TEST_APPLY"))&&lab_live_frame(i,livePixels,sizeof(livePixels),&fw,&fh)){
        if(liveTexture.id&&(liveTexture.width!=fw||liveTexture.height!=fh)){UnloadTexture(liveTexture);liveTexture=(Texture2D){0};}
        if(!liveTexture.id){Image frame={livePixels,fw,fh,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8};liveTexture=LoadTextureFromImage(frame);SetTextureFilter(liveTexture,TEXTURE_FILTER_BILINEAR);}else UpdateTexture(liveTexture,livePixels);
        liveLastFrame=GetTime();
    }
    bool live=liveTexture.id&&GetTime()-liveLastFrame<3;
    bool thumb=!live&&*lab_preview(i)&&ThumbnailReady(i);
    if(live||thumb)Artwork(live?liveTexture:wallpapers[i].texture,preview,false);
    else Icon(UI_LIVE,(Vector2){preview.x+preview.width/2,preview.y+preview.height/2},muted,false);
    if(!live&&!lab_option("simple_ui")&&!lab_uses_awww(i)){
        const char* state=*lab_reason(i)?lab_tr("Scena non supportata"):applying?lab_tr("Caricamento scena..."):lab_tr("In attesa della scena live");
        PreviewLabel(preview,state,true);
    }
    if(thumb)PreviewLabel(preview,!strcmp(lab_origin(i),"local")?lab_tr("Anteprima"):lab_tr("Miniatura del Workshop"),false);
    else if(live&&i==lab_current()){
        const char* badge=lab_screen()<lab_monitor_count()?TextFormat("%s · %s",lab_tr("ATTIVO"),lab_monitor_name(lab_screen())):lab_tr("ATTIVO");
        PreviewLabel(preview,badge,false);
    }
    y+=previewHeight+18;
    y+=TextLines(lab_title(i),x,y,w,22,3,AppTheme.text)+12;
    y+=TextLines(TextFormat("%s · %s",TypeLabel(i),ResolutionLabel(i)),x,y,w,14,2,muted)+6;
    if(lab_supported_count(i)>1)y+=TextLines(TextFormat(lab_tr("Risoluzioni dichiarate: %s"),lab_supported_resolutions(i)),x,y,w,13,3,muted)+10;
    const char* source=!strcmp(lab_origin(i),"local")?lab_tr("Locale"):"Steam";UiText(source,x,y,12,AppTheme.border);y+=28;
    if(InspectorSection(0,x,&y,w,lab_tr("Display di destinazione"))){
        if(lab_mode()==2&&lab_monitor_count())TextLines(lab_monitor(lab_screen()),x,y,w,13,2,muted);else TextLines(lab_mode()==0?lab_tr("Tutti i display · Panoramico"):lab_tr("Tutti i display · Duplicato"),x,y,w,12,2,muted);y+=28;
        int next;
        if(lab_mode()==2&&lab_monitor_count()){const char* outputs[32];int count=lab_monitor_count()<32?lab_monitor_count():32;for(int n=0;n<count;n++)outputs[n]=lab_monitor(n);int screen=lab_screen();next=Choice(81,x,&y,w,lab_tr("Display di destinazione"),outputs,count,screen);if(next!=screen)lab_set_screen(next);}
        if(!lab_uses_awww(i) && RenderResolutionChoice(i,false,x,&y,w) && !uiSmoke)applying=lab_start(i,0);
        if(lab_variant_count(i)>0){
            int variant=lab_variant_selected(i),variants=fminf(94,lab_variant_count(i));const char* options[96];options[0]=lab_tr("Originale / automatica");for(int v=0;v<variants;v++)options[v+1]=lab_variant_label(i,v);choiceEnabled=variants>0;next=Choice(70,x,&y,w,lab_tr("Risoluzione dello sfondo"),options,variants+1,variant+1);choiceEnabled=true;if(next!=variant+1&&lab_variant_set(i,next-1)&&!uiSmoke)applying=lab_start(i,0);y+=10;
        }
    }
    if(lab_uses_awww(i)){UiText("awww",x,y,14,AppTheme.text);y+=24;y+=TextLines(lab_tr("Configura la transizione awww nella sezione Carousel."),x,y,w,13,3,muted)+16;}
    else{
        if(InspectorSection(1,x,&y,w,lab_tr("Immagine e ritaglio"))){y+=ImageControls(i,x,y,w);y+=PlacementControls(i,x,y,w)+12;}
        if(InspectorSection(2,x,&y,w,lab_tr("Riproduzione"))){UiText(TextFormat("%d FPS",lab_option("fps")),x,y,12,muted);y+=25;y+=WallpaperPlayback(i,x,y,w)+10;}
    }
    if(lab_property_count(i)&&InspectorSection(3,x,&y,w,lab_tr("Impostazioni del progetto"))){y+=CreatorControls(i,x,y,w)+12;}
    if(page==1){
        if(Button((Rectangle){x,y,(w-8)/2,36},lab_tr("Precedente"),false,!applying))applying=lab_next(-1);
        if(Button((Rectangle){x+(w+8)/2,y,(w-8)/2,36},lab_tr("Successivo"),false,!applying))applying=lab_next(1);y+=46;
    }
    if(page==1&&lab_favorite(i)){
        if(Button((Rectangle){x,y,(w-8)/2,36},lab_tr("Sposta prima"),false,!applying)){ChangeFavorite(i,-1);}
        if(Button((Rectangle){x+(w+8)/2,y,(w-8)/2,36},lab_tr("Sposta dopo"),false,!applying)){ChangeFavorite(i,1);}y+=52;
    }

    if(!lab_uses_awww(i))y+=CreatorReset(i,x,y,w);
    if(*lab_reason(i))y+=TextLines(lab_reason(i),x,y,w,14,4,DangerInk());
    float maxScroll=fmaxf(0,y+20+detailScrollDraw-body.y-body.height);detailScroll=Clamp(detailScroll,0,maxScroll);
    EndScissorMode();inputClip=saved;
    if(maxScroll>0){float thumb=fmaxf(28,body.height*body.height/(body.height+maxScroll));ThemePanel((Rectangle){panel.x+actual-7,body.y+(body.height-thumb)*detailScrollDraw/maxScroll,3,thumb},1,8,muted);}
    // Keep the actions visible even on short, tiled windows.
    DrawRectangle(panel.x+1,actions-9,actual-2,118,surface);DrawLine(x,actions-9,x+w,actions-9,lineColor);
    if(GlyphButton((Rectangle){x,actions,w,42},UI_STAR,lab_favorite(i),!applying,lab_favorite(i)?lab_tr("Rimuovi dal carousel"):lab_tr("Aggiungi al carousel")))ToggleStar(i);
    actions+=50;
    if(ActionGlyphButton((Rectangle){x,actions,w,42},UI_TRASH,!applying,lab_tr("Elimina sfondo")))RequestDelete(i);
}
static void StatusBar(int sw,int sh){
    DrawRectangle(0,sh-statusHeight,sw,statusHeight,surface);DrawLine(0,sh-statusHeight,sw,sh-statusHeight,lineColor);
    int active=lab_current();const char* error=lab_error();bool hasError=*error;
    if(recordingKey&&!settingsOpen){
        TextLines(*notice?lab_tr(notice):lab_tr("Premi i tasti. Esc annulla."),24,sh-30,sw-48,14,1,AppTheme.text);
        return;
    }
    if(!settingsOpen&&DrawFeedback((Rectangle){14,sh-39,sw-28,36}))return;
    const char* message;
    if(lab_files_busy())message=lab_tr("Selezione o importazione file in corso...");
    else if(page==3&&lab_ws_number(-1,"busy"))message=lab_tr("Ricerca su Steam...");
    else if(scanning)message=lab_tr("Sto aggiornando la libreria…");
    else if(applying)message=lab_tr("Sto applicando lo sfondo…");
    else if(hasError)message=error;
    else if(active>=0)message=TextFormat(lab_tr("In riproduzione · %s"),lab_title(active));
    else if(LibraryView()!=CLASSIC&&libraryTotal&&selected_index>=0&&!*lab_reason(selected_index))
        message=TextFormat("↵   %s",lab_tr("Applica"));
    else message=lab_tr("Scegli uno sfondo da applicare");
    Color signal=hasError?DangerInk():active>=0?AppTheme.border:muted;
    DrawCircle(26,sh-21,4,signal);
    const char* status=lab_status();
    float width=fminf(sw*.46f,UiMeasure(status,14)+4);
    TextLines(message,39,sh-30,sw-width-88,14,1,hasError?signal:muted);
    TextLines(status,sw-24-width,sh-30,width,14,1,muted);
}
static void Modals(int sw,int sh){
    if(displayPopup){
        modalDrawing=true;DrawRectangle(0,0,sw,sh,Fade(BLACK,.64f));
        float width=fminf(720,sw-64),height=fminf(700,sh-90);Rectangle box={(sw-width)/2,(sh-height)/2,width,height};ThemePanel(box,.04f,12,surface);
        if(GlyphButton((Rectangle){box.x+width-48,box.y+12,32,32},UI_CLOSE,false,!applying,"")){displayPopup=false;displayDragging=-1;}
        Rectangle savedClip=inputClip;Rectangle body={box.x+20,box.y+18,width-40,height-36};inputClip=body;if(displayDragging<0&&CheckCollisionPointRec(GetMousePosition(),body))displayPopupScroll=Clamp(displayPopupScroll-ScrollInput(body)*48,0,fmaxf(0,displayContentHeight-body.height));displayPopupScrollDraw=SmoothScroll(displayPopupScrollDraw,displayPopupScroll);BeginScissorMode(body.x,body.y,body.width,body.height);
        DisplayEditor(body.x,body.y-displayPopupScrollDraw,body.width);EndScissorMode();inputClip=savedClip;modalDrawing=false;
    }
    if(settingsOpen){
        modalDrawing=true;DrawRectangle(0,0,sw,sh,Fade(BLACK,0.64f));
        float mw=fminf(940,sw-48),mh=fminf(704,sh-64);Rectangle box={(sw-mw)/2,(sh-mh)/2,mw,mh};SurfaceShadow(box,14);ThemePanel(box,0.04f,12,surface);
        UiText(lab_tr("Impostazioni"),box.x+24,box.y+23,25,AppTheme.text);
        if(GlyphButton((Rectangle){box.x+box.width-58,box.y+15,36,36},UI_CLOSE,false,!applying,"")){settingsOpen=false;displayDragging=-1;SetRecording(false);}
        DrawLine(box.x,box.y+66,box.x+box.width,box.y+66,lineColor);
        DrawLine(box.x,box.y+box.height-64,box.x+box.width,box.y+box.height-64,lineColor);
        SettingsBody((Rectangle){box.x,box.y+66,box.width,box.height-130});
        int y=box.y+box.height-56;
        bool showing=DrawFeedback((Rectangle){box.x+20,y,box.width-(settingsTab==1?290:40),36});
        if(!showing&&applying)TextLines(lab_tr("Sto applicando lo sfondo…"),box.x+24,y+12,box.width-290,14,1,muted);
        if(settingsTab!=0){
            if(!showing&&settingsTab==1&&!applying)TextLines(lab_tr("Audio aggiornato subito · altre opzioni al prossimo Applica"),box.x+24,y+12,box.width-290,14,1,muted);
            if(!showing&&recordingKey)TextLines(*notice?lab_tr(notice):lab_tr("Premi i tasti. Esc annulla."),box.x+24,y+12,box.width-48,14,1,muted);
            if(settingsTab==1&&Button((Rectangle){box.x+box.width-254,y,230,36},lab_tr("Applica allo sfondo attuale"),true,!applying&&lab_current()>=0))applying=lab_start(lab_current(),0);
        }
        modalDrawing=false;
    }
    if(deleteIndex>=0){
        if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&GetTime()-deleteOpenedAt>0.12)deleteReady=true;
        modalDrawing=true;DrawRectangle(0,0,sw,sh,Fade(BLACK,0.68f));
        bool deletingActive=deleteIndex==lab_current();int h=deletingActive?350:300;int w=560,x=(sw-w)/2,y=(sh-h)/2;
        ThemePanel((Rectangle){x,y,w,h},0.06f,12,surface);
        DrawCircle(x+40,y+42,20,Fade(DangerInk(),.12f));
        Icon(UI_TRASH,(Vector2){x+40,y+42},DangerInk(),false);
        ClippedText(lab_tr("Eliminare questo sfondo?"),(Rectangle){x+72,y+27,w-96,35},23,AppTheme.text);
        TextLines(lab_title(deleteIndex),x+28,y+82,w-56,20,2,AppTheme.text);
        TextLines(lab_tr("Puoi recuperarlo dal cestino. Se mantieni l’iscrizione, Steam potrebbe scaricarlo di nuovo."),x+28,y+148,w-56,16,3,muted);
        if(deletingActive)TextLines(lab_tr("Passerà al primo altro preferito disponibile, oppure al primo sfondo della libreria."),x+28,y+222,w-56,14,2,AppTheme.border);
        if(Button((Rectangle){x+28,y+h-62,150,40},lab_tr("Annulla"),false,deleteReady))deleteIndex=-1;
        if(DangerButton((Rectangle){x+204,y+h-62,328,40},lab_tr("Sposta nel cestino"),deleteReady)){
            int target=deleteIndex;deleteIndex=-1;
            if(lab_delete(target))applying=true;else Notify(lab_error(),UNDO_NONE,true);
        }
        modalDrawing=false;
    }
}
static void SearchInput(void){
    if(EditInput(&searchEdit,searchBuffer,sizeof(searchBuffer))){g_scroll.y=0;if(page==3)wsFiltersDirty=true;}
    searchBufferCount=strlen(searchBuffer);if(IsKeyPressed(KEY_ENTER))isSearching=false;
}
static void GeometryCenters(FILE* f,const Rectangle* rects,int count){fprintf(f,"[");for(int i=0;i<count;i++)fprintf(f,"%s[%.1f,%.1f]",i?",":"",rects[i].x+rects[i].width/2,rects[i].y+rects[i].height/2);fprintf(f,"]");}
static void CustomizationGeometry(FILE* f){
    fprintf(f,"},\"workshop\":{\"selected\":%d,\"count\":%d,\"busy\":%s,\"revision\":%d,\"search\":[%.1f,%.1f],\"download\":[%.1f,%.1f],\"author\":[%.1f,%.1f],\"logic\":[%.1f,%.1f],\"cards\":",wsSelected,lab_ws_count(),lab_ws_number(-1,"busy")?"true":"false",wsSeenRevision,wsSearchButton.x+wsSearchButton.width/2,wsSearchButton.y+wsSearchButton.height/2,wsDownloadButton.x+wsDownloadButton.width/2,wsDownloadButton.y+wsDownloadButton.height/2,wsAuthorControl.x+wsAuthorControl.width/2,wsAuthorControl.y+wsAuthorControl.height/2,wsLogicControl.x+wsLogicControl.width/2,wsLogicControl.y+wsLogicControl.height/2);GeometryCenters(f,wsResultCards,lab_ws_count());
    fprintf(f,",\"tags\":");GeometryCenters(f,wsTagRows,wsTagCount);
    fprintf(f,"},\"choice_open\":%d,\"choice_scroll\":%d,\"choices\":{",choiceOpen,choiceScroll);bool choiceComma=false;
    for(int n=0;n<CHOICE_COUNT;n++)if(choiceControls[n].width>0){fprintf(f,"%s\"%d\":{\"control\":[%.1f,%.1f],\"options\":",choiceComma?",":"",n,choiceControls[n].x+choiceControls[n].width/2,choiceControls[n].y+choiceControls[n].height/2);GeometryCenters(f,choiceRows[n],choiceCounts[n]);fprintf(f,",\"kind\":\"%s\",\"value\":%d}",choiceToggle[n]?"toggle":"dropdown",choiceToggleValue[n]);choiceComma=true;}
    fprintf(f,"},\"header\":{");Rectangle rects[]={headerFilter,headerMoon,headerRefresh,headerDisplay,headerSettings,headerLibrary,headerCarousel,headerWorkshop,headerImport,headerIntegrations,headerFavorites};const char* names[]={"filter","moon","refresh","display","settings","library","carousel","workshop","import","integrations","favorites"};
    for(int i=0;i<11;i++)fprintf(f,"%s\"%s\":[%.1f,%.1f]",i?",":"",names[i],rects[i].x+rects[i].width/2,rects[i].y+rects[i].height/2);
    fprintf(f,"},\"feedback\":{\"visible\":%d,\"undo\":%d,\"error\":%d,\"button\":[%.1f,%.1f],\"hint\":%d,\"motion\":%d},",FeedbackAvailable(),FeedbackAvailable()?feedback.undo:0,feedback.error,feedback.action.x+feedback.action.width/2,feedback.action.y+feedback.action.height/2,hint.visible,UiMotionActive());
    fprintf(f,"\"shortcut_super\":[%.1f,%.1f],",shortcutSuper.x+shortcutSuper.width/2,shortcutSuper.y+18);
    fprintf(f,"\"shortcut\":[%.1f,%.1f],\"settings_tabs\":",shortcutControl.x+shortcutControl.width/2,shortcutControl.y+shortcutControl.height/2);GeometryCenters(f,settingsTabs,9);fprintf(f,",\"integration_tabs\":");GeometryCenters(f,integrationTabs,2);
    fprintf(f,",\"preview_rect\":[%.1f,%.1f,%.1f,%.1f],\"library_cards\":[",inspectorPreviewRect.x,inspectorPreviewRect.y,inspectorPreviewRect.width,inspectorPreviewRect.height);for(int n=0;n<wallpaper_count;n++){Rectangle r=libraryCards[n];fprintf(f,"%s[%.1f,%.1f,%.1f,%.1f]",n?",":"",r.x,r.y,r.width,r.height);}fprintf(f,"]");
    fprintf(f,",\"library_view\":%d,\"library_apply\":[%.1f,%.1f],\"library_hero\":[%.1f,%.1f,%.1f,%.1f],\"view_buttons\":",lab_option("library_view"),libraryApply.x+libraryApply.width/2,libraryApply.y+20,libraryHero.x,libraryHero.y,libraryHero.width,libraryHero.height);
    GeometryCenters(f,libraryViewButtons,4);
    fprintf(f,",\"inspector_sections\":");GeometryCenters(f,inspectorSectionRows,4);
    fprintf(f,",\"choice_list\":[%.1f,%.1f,%.1f,%.1f],\"choice_thumb\":[%.1f,%.1f,%.1f,%.1f]",choiceList.x,choiceList.y,choiceList.width,choiceList.height,choiceThumb.x,choiceThumb.y,choiceThumb.width,choiceThumb.height);
    fprintf(f,",\"creator_binary\":[");for(int n=0;n<creatorBinaryCount;n++){Rectangle r=creatorBinaryRows[n];fprintf(f,"%s{\"property\":%d,\"value\":%d,\"control\":[%.1f,%.1f]}",n?",":"",creatorBinaryProps[n],creatorBinaryValues[n],r.x+r.width-30,r.y+r.height/2);}fprintf(f,"]");
    fprintf(f,",\"mirror_toggles\":");GeometryCenters(f,mirrorToggles,2);fprintf(f,",\"image_resets\":");GeometryCenters(f,imageResetButtons,1);
    fprintf(f,",\"image_tracks\":[");for(int n=0;n<3;n++)fprintf(f,"%s[%.1f,%.1f,%.1f]",n?",":"",adjustmentTracks[n].x,adjustmentTracks[n].y,adjustmentTracks[n].width);fprintf(f,"],\"opacity_track\":[%.1f,%.1f,%.1f],\"library_total\":%d,\"library_page\":%d",opacityTrack.x,opacityTrack.y,opacityTrack.width,libraryTotal,libraryPage);
    fprintf(f,",\"general_font_check\":[%.1f,%.1f],\"effective_font\":\"%s\",\"general_font_enabled\":%s",generalFontCheck.x+30,generalFontCheck.y+17,lab_font_family(),lab_option("general_font_enabled")?"true":"false");
    fprintf(f,",\"background_button_size\":[%.1f,%.1f],\"workshop_scroll\":[%.2f,%.2f],\"text_rasterizations\":%u",backgroundPick.width,backgroundPick.height,wsScroll,wsScrollDraw,shapedRasterizations);
    fprintf(f,",\"app_background_controls\":[[%.1f,%.1f],[%.1f,%.1f]]",backgroundPick.x+backgroundPick.width/2,backgroundPick.y+backgroundPick.height/2,backgroundClear.x+backgroundClear.width/2,backgroundClear.y+backgroundClear.height/2);
    fprintf(f,",\"resolution_groups\":");GeometryCenters(f,groupChecks,6);
    fprintf(f,",\"theme_variants\":");GeometryCenters(f,variantChoices,2);
    fprintf(f,",\"themes\":");GeometryCenters(f,themeChoices,LAB_THEME_COUNT);fprintf(f,",\"languages\":");GeometryCenters(f,languageChoices,lab_language_count());fprintf(f,",\"density\":");GeometryCenters(f,densityChoices,3);
    fprintf(f,",\"zoom_track\":[%.1f,%.1f,%.1f],\"creator_reset\":[%.1f,%.1f],\"color_swatch\":[%.1f,%.1f],\"color_box\":[%.1f,%.1f,%.1f,%.1f]",zoomTrack.x,zoomTrack.y,zoomTrack.width,creatorReset.x+creatorReset.width/2,creatorReset.y+creatorReset.height/2,creatorColorSwatch.x+creatorColorSwatch.width/2,creatorColorSwatch.y+creatorColorSwatch.height/2,creatorColorBox.x,creatorColorBox.y,creatorColorBox.width,creatorColorBox.height);
    fprintf(f,",\"color_hue\":[%.1f,%.1f,%.1f,%.1f]",creatorHue.x,creatorHue.y,creatorHue.width,creatorHue.height);
    fprintf(f,",\"stop_and_quit\":[%.1f,%.1f],\"power_rect\":[%.1f,%.1f,%.1f,%.1f],\"header_decoration\":[%.1f,%.1f,%.1f,%.1f]",headerPower.x+headerPower.width/2,headerPower.y+headerPower.height/2,headerPower.x,headerPower.y,headerPower.width,headerPower.height,headerDecoration.x,headerDecoration.y,headerDecoration.width,headerDecoration.height);
    LoginGeometry(f);
    fprintf(f,",\"login_header\":[%.1f,%.1f]",headerLogin.x+headerLogin.width/2,headerLogin.y+headerLogin.height/2);
    fprintf(f,",\"display_cards\":");GeometryCenters(f,displayCards,lab_monitor_count());fprintf(f,",\"display_selected\":%d,\"screen\":%d,\"animation_controls\":",displaySelected,lab_screen());Rectangle animations[]={switcherEye,transitionEye,switcherCustomize,transitionCustomize};GeometryCenters(f,animations,4);
    fprintf(f,",\"number_tracks\":{");bool firstNumber=true;for(int id=0;id<256;id++)if(numberTracks[id].width){Rectangle r=numberTracks[id];fprintf(f,"%s\"%d\":[%.1f,%.1f,%.1f]",firstNumber?"":",",id,r.x,r.y,r.width);firstNumber=false;}fprintf(f,"}");
    fprintf(f,",\"number_fields\":{");bool firstField=true;for(int id=0;id<256;id++)if(numberFields[id].width){Rectangle r=numberFields[id],up=numberUp[id],down=numberDown[id];fprintf(f,"%s\"%d\":{\"value\":[%.1f,%.1f],\"up\":[%.1f,%.1f],\"down\":[%.1f,%.1f]}",firstField?"":",",id,r.x+r.width/2,r.y+r.height/2,up.x+up.width/2,up.y+up.height/2,down.x+down.width/2,down.y+down.height/2);firstField=false;}fprintf(f,"}");
    fprintf(f,",\"display_save\":[%.1f,%.1f]",displaySaveButton.x+displaySaveButton.width/2,displaySaveButton.y+displaySaveButton.height/2);
    fprintf(f,",\"display_control\":[%.1f,%.1f]",headerDisplay.x+headerDisplay.width/2,headerDisplay.y+headerDisplay.height/2);
    fprintf(f,",\"language_control\":[%.1f,%.1f]",languageControl.x+languageControl.width/2,languageControl.y+languageControl.height/2);
    fprintf(f,",\"font_control\":[%.1f,%.1f],\"fonts\":",fontControl.x+fontControl.width/2,fontControl.y+fontControl.height/2);GeometryCenters(f,fontChoices,lab_font_count());
}
static void CommitLibraryScan(pthread_t* loaders){
    char selectedPath[4096]="";if(selected_index>=0&&selected_index<lab_count())snprintf(selectedPath,sizeof(selectedPath),"%s",lab_path(selected_index));
    StopLoaders(loaders,4);
    for(int i=0;i<wallpaper_count;i++){if(atomic_load(&wallpapers[i].loaded))UnloadTexture(wallpapers[i].texture);if(atomic_load(&imagePending[i]))UnloadImage(pendingImages[i]);free(wallpapers[i].path);free(wallpapers[i].filename);}
    memset(wallpapers,0,sizeof(wallpapers));memset(pendingImages,0,sizeof(pendingImages));memset(deleted,0,sizeof(deleted));
    LoginClearTextures();
    libraryDirty=true;lab_rescan_commit();LoadWallpapers(NULL);selected_index=-1;
    for(int i=0;i<wallpaper_count;i++)if(!strcmp(selectedPath,lab_path(i))){selected_index=i;break;}
    if(selected_index<0)detailOpen=false;placementItem=-1;liveItem=-1;creatorItem=-1;creatorDrag=creatorCombo=creatorEdit=-1;g_hoveredIndex=selected_index;memset(starPulse,0,sizeof(starPulse));
    if(liveTexture.id){UnloadTexture(liveTexture);liveTexture=(Texture2D){0};}
    for(int n=0;n<4;n++)pthread_create(&loaders[n],NULL,LoaderThread,NULL);
    if(wallpaper_count==1)snprintf(notice,sizeof(notice),"1 sfondo");
    else snprintf(notice,sizeof(notice),"Libreria aggiornata · %d sfondi",wallpaper_count);
}
int selector_main(int argc,char**argv){
    LoadDefaultConfig();ParseConfigFile();g_base_thumb_size=420;g_max_threads=4;g_max_fps=90;
    SetTraceLogLevel(LOG_WARNING);LoadWallpapers(NULL);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|((lab_option("window_transparency")||lab_option("simple_ui"))?0:FLAG_MSAA_4X_HINT)|FLAG_WINDOW_TRANSPARENT|(getenv("WALLPAPER_LAB_UI_HIDDEN")?FLAG_WINDOW_HIDDEN:0));InitWindow(1440,900,"Wallpaper Lab");
    // Window managers do not always constrain the initial client to the display.
    // Leave room for decorations and preserve smaller compositor-assigned sizes.
    if(!getenv("WALLPAPER_LAB_UI_HIDDEN")&&GetMonitorCount()>0){
        int monitor=GetCurrentMonitor();
        int width=GetMonitorWidth(monitor),height=GetMonitorHeight(monitor);
        int w=GetScreenWidth(),h=GetScreenHeight();
        if(width>0&&height>0&&(w>width-32||h>height-64)){
            SetWindowSize(fminf(w,fmaxf(1000,width-32)),fminf(h,fmaxf(720,height-64)));
        }
    }
    SetAppIcon();SetWindowMinSize(1000,720);SetExitKey(KEY_NULL);SetTargetFPS(g_max_fps);
    InitBackdrop();InitIconAtlas();
    selected_index=lab_current();detailOpen=false;
    if(argc>1&&!strcmp(argv[1],"--display-settings")){settingsOpen=true;settingsTab=0;}
    if(argc>1&&!strcmp(argv[1],"--appearance-settings")){settingsOpen=true;settingsTab=3;}
    if(argc>1&&!strcmp(argv[1],"--playback-settings")){settingsOpen=true;settingsTab=1;}
    if(argc>1&&!strcmp(argv[1],"--language-settings")){settingsOpen=true;settingsTab=4;}
    bool integrationEntry=argc>1&&!strcmp(argv[1],"--integrations");
    if(argc>1&&!strcmp(argv[1],"--login-editor")){if(lab_login_enabled())ChangePage(5);else{settingsOpen=true;settingsTab=7;}}
    if(integrationEntry){ChangePage(2);settingsTab=7;}
    filterSize=lab_option("filter_width")>0?lab_option("filter_width"):260;
    if(argc>1&&(!strcmp(argv[1],"--workshop")||!strcmp(argv[1],"--workshop-ui-test"))){ChangePage(3);filtersOpen=true;}
    bool uiTest=argc>1&&!strcmp(argv[1],"--ui-test");uiSmoke=uiTest||getenv("WALLPAPER_LAB_UI_READ_ONLY");inspectorSize=lab_option("inspector_width")>0?lab_option("inspector_width"):390;if(uiTest){smokeStage=0;smokeStart=GetTime();}
    pthread_t loaders[4];for(int n=0;n<4;n++)pthread_create(&loaders[n],NULL,LoaderThread,NULL);
    float refreshClock=0,stateClock=0;
    double activeUntil=GetTime()+1.25;
    while(!WindowShouldClose()&&!quitWallpaperLab){
        // Preserve the full interactive cadence through animation easing.
        Vector2 motion=GetMouseDelta();
        if(motion.x || motion.y || GetMouseWheelMove() || IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
           IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) ||
           IsWindowResized() || IsFileDropped() || applying || scanning ||
           transitionPreview || switcherPreview || animationCustomize || isSearching ||
           loginSearching || loginEditing>=0 || outstanding || uiTest)
            activeUntil=GetTime()+1.25;
        bool simple=lab_option("simple_ui");
        int activeFPS=simple?45:g_max_fps;
        bool active=GetTime()<activeUntil||UiMotionActive()||(!lab_option("reduce_motion")&&GetTime()-feedback.started<.15);
        bool animated=!lab_option("reduce_motion")&&(CyberTheme()||PixelTheme()||detailOpen);
        int idleFPS=simple?(IsWindowFocused()?12:6):(IsWindowFocused()?(animated?30:20):12);
        // Wait inside the input poll so a click wakes the selector immediately.
        // Keep a finite timeout for status updates and asynchronous completions.
        SetTargetFPS(active?activeFPS:0);
        SetEventWaitTimeout(active?0.0:1.0/idleFPS);
        lab_login_poll();
        if(integrationEntry){integrationEntry=false;if(IntegrationsEnabled())ChangePage(4);}
        if(page==5&&!lab_login_enabled())ChangePage(0);
        if(page==4&&!IntegrationsEnabled()){choiceOpen=-1;ChangePage(0);}
        if(argc>1&&!strcmp(argv[1],"--workshop-ui-test")&&GetTime()>6)break;
        if(IsFileDropped()){FilePathList dropped=LoadDroppedFiles();if(!lab_files_busy()&&!applying)lab_import_files((const char* const*)dropped.paths,dropped.count);UnloadDroppedFiles(dropped);}
        int filesResult=lab_files_poll();if(filesResult==1&&!scanning)StartLibraryScan();
        if(filesResult==2)Notify(lab_tr("Impostazioni salvate"),UNDO_NONE,false);
        if(filesResult<0)Notify(lab_error(),UNDO_NONE,true);
        WorkshopTick();if(!scanning&&!applying&&lab_ws_installed())StartLibraryScan();
        if(scanning){int ready=lab_rescan_ready();if(ready){scanning=false;if(ready>0)CommitLibraryScan(loaders);else Notify(lab_error(),UNDO_NONE,true);}}
        ApplyTheme();int sw=GetScreenWidth(),sh=GetScreenHeight();float dt=fminf(GetFrameTime(),0.05f);SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        inputClip=(Rectangle){0,0,sw,sh};switcherPreviewBlocks=lab_switcher_preview_active();inputBlocked=transitionPreview||switcherPreview||animationCustomize||switcherPreviewBlocks||lab_files_busy()||displayPopup||settingsOpen||deleteIndex>=0||scanning;
        for(int i=0;i<wallpaper_count;i++)starPulse[i]=fmaxf(0,starPulse[i]-dt*2.8f);
        int completed=lab_poll();
        if(completed==1&&smokeApplyStarted)smokeApplySucceeded=true;
        if(smokeApplySucceeded)smokeFramesAfterApply++;
        if(uiTest&&getenv("WALLPAPER_LAB_TEST_APPLY")&&!smokeApplyStarted&&GetTime()-smokeStart>1){
            int target=selected_index>=0?selected_index:wallpaper_count?0:-1;
            if(target>=0){smokeApplyStarted=true;applying=lab_start(target,0);}
        }
        int removed=lab_deleted();if(removed>=0){libraryDirty=true;deleted[removed]=true;if(selected_index==removed){selected_index=lab_current();detailOpen=selected_index>=0;}Notify(lab_tr("Sfondo spostato nel cestino"),UNDO_NONE,false);}
        if(completed){applying=false;if(completed>0&&removed<0)snprintf(notice,sizeof(notice),"%s",completed==1?"Sfondo applicato":"Scena live aperta in una finestra separata");}
        if(completed<0){notice[0]=0;Notify(lab_error(),UNDO_NONE,true);}
        if(*notice&&!recordingKey){
            Notify(lab_tr(notice),UNDO_NONE,*lab_error()!=0);
            notice[0]=0;
        }
        refreshClock+=dt;if(refreshClock>1&&!applying){lab_refresh();if(page==1||favoritesOnly)libraryDirty=true;refreshClock=0;}
        if(!settingsOpen&&page!=2&&(settingsSearching||*settingsQuery))ResetSettingsSearch();
        bool textActive=settingsSearching||settingEdit>=0||colorPickerNumeric>=0||isSearching||creatorEdit>=0||wsAuthorEditing||placementAxis>=0||loginEditing>=0||loginSearching||loginPresetEditing;
        bool tab=!recordingKey&&choiceOpen<0&&IsKeyPressed(KEY_TAB);
        if(tab&&textActive){
            if(settingEdit>=0)CommitSettingNumber();
            settingsSearching=isSearching=wsAuthorEditing=loginSearching=loginPresetEditing=false;
            creatorEdit=loginEditing=placementAxis=colorPickerNumeric=-1;
        }
        int scope=page+8*settingsTab+128*settingsOpen+256*displayPopup+512*(deleteIndex>=0)+1024*(animationCustomize!=0)+2048*switcherPreview+4096*transitionPreview+8192*lab_login_review();
        UiMotionBegin(GetTime(),scope,lab_option("reduce_motion"));
        if(!textActive&&(!inputBlocked||settingsOpen)&&IsControlKeyPressed(KEY_Z)&&FeedbackAvailable())UndoFeedback();
        ControlBegin((ControlFrame){
            .scope=scope,.tab=tab?(IsShiftKeyPressed(KEY_TAB)?-1:1):0,
            .press=IsMouseButtonPressed(MOUSE_BUTTON_LEFT),.release=IsMouseButtonReleased(MOUSE_BUTTON_LEFT),
            .activate=!textActive&&!recordingKey&&choiceOpen<0&&(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)||IsKeyPressed(KEY_SPACE)),
            .cancel=IsKeyPressed(KEY_ESCAPE)||!IsWindowFocused()
        });
        ColorPickerPoll();if(colorPickerNumeric>=0){isSearching=false;creatorEdit=-1;wsAuthorEditing=false;placementAxis=-1;loginEditing=-1;loginSearching=false;loginPresetEditing=false;}bool escape=IsKeyPressed(KEY_ESCAPE);if(escape&&ColorPickerEscape())escape=false;if(UpdateSettingNumber())escape=false;
        if(escape&&(settingsSearching||*settingsQuery)){ResetSettingsSearch();escape=false;}
        if(escape&&page==5&&lab_login_review()&&!settingsOpen&&choiceOpen<0){lab_login_confirm(0);escape=false;}
        if(lab_switcher_preview_active()&&(escape||IsMouseButtonPressed(MOUSE_BUTTON_LEFT))){lab_cancel_switcher_preview();escape=false;}
        if(escape&&(transitionPreview||switcherPreview||animationCustomize)){if(choiceOpen>=0)choiceOpen=-1;else{transitionPreview=switcherPreview=false;animationCustomize=0;}escape=false;}
        if(escape&&page==5&&(loginSearching||loginEditing>=0||loginPresetEditing)){loginSearching=false;loginEditing=-1;loginPresetEditing=false;escape=false;}
        if(escape){if(choiceOpen>=0)choiceOpen=-1;else if(creatorEdit>=0)creatorEdit=-1;else if(wsAuthorEditing)wsAuthorEditing=false;else if(placementAxis>=0)placementAxis=-1;else if(recordingKey)SetRecording(false);else if(deleteIndex>=0)deleteIndex=-1;else if(displayPopup){displayPopup=false;displayDragging=-1;}else if(settingsOpen&&choiceOpen>=0)choiceOpen=-1;else if(settingsOpen)settingsOpen=false;else if(isSearching)isSearching=false;else if(detailOpen)detailOpen=false;else if(page==3&&wsSelected>=0)wsSelected=-1;else if(page!=0)ChangePage(0);}
        if(page==5&&!loginTab&&!inputBlocked&&IsControlKeyPressed(KEY_L)){loginSearching=true;loginEditing=-1;choiceOpen=-1;EditFocus(&loginSearchEdit,loginSearch,true);}
        if(recordingKey)RecordShortcut();
        else if(!inputBlocked&&!ManagementPage()&&IsControlKeyPressed(KEY_L)){FocusSearch(true);creatorEdit=-1;wsAuthorEditing=false;}
        else if(isSearching&&!inputBlocked&&!ManagementPage()){SearchInput();if(page==3&&IsKeyPressed(KEY_ENTER))WorkshopSearch(1);}
        else if(!inputBlocked&&!ManagementPage()){
            if(IsKeyPressed(KEY_SLASH))FocusSearch(false);

        }
        int indices[MAX_POSSIBLE_WALLPAPERS],count=VisibleWallpapers(indices);
        if(!inputBlocked&&!isSearching&&!wsAuthorEditing&&creatorEdit<0&&!recordingKey&&placementAxis<0&&!ManagementPage()&&page!=3){
            int dir=IsKeyPressed(KEY_RIGHT)?1:IsKeyPressed(KEY_LEFT)?-1:0;
            if(dir&&count&&choiceOpen<0){int at=-1;for(int n=0;n<count;n++)if(indices[n]==selected_index)at=n;at=(at+dir+count)%count;SelectItem(indices[at],at);}
        }
        filterWidth=filtersOpen&&!ManagementPage()?Clamp(filterSize,220,fminf(600,sw*.45f)):0;
        Rectangle filterDivider={filterWidth-6,headerHeight,12,sh-headerHeight-statusHeight};
        if(filtersOpen&&!inputBlocked&&!ManagementPage()){bool hot=CheckCollisionPointRec(GetMousePosition(),filterDivider);if(hot||filterResizing)SetMouseCursor(MOUSE_CURSOR_RESIZE_EW);if(hot&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))filterResizing=true;if(filterResizing){filterSize=Clamp(GetMouseX(),220,fminf(600,sw*.45f));filterWidth=filterSize;if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){filterResizing=false;lab_set_option("filter_width",filterSize);}}}
        if(filterResizing)inputBlocked=true;
        float maxInspector=fmaxf(280,fminf(sw*0.65f,sw-filterWidth-250));
        inspectorSize=Clamp(inspectorSize,280,maxInspector);
        Rectangle divider={sw-detailWidth-6,page==1?235:headerHeight,12,sh-210};
        if((page==3?wsSelected>=0:detailOpen)&&!inputBlocked&&!ManagementPage()){
            bool hot=CheckCollisionPointRec(GetMousePosition(),divider);
            if(hot||detailResizing)SetMouseCursor(MOUSE_CURSOR_RESIZE_EW);
            if(hot&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))detailResizing=true;
            if(detailResizing){inspectorSize=Clamp(sw-GetMouseX(),280,maxInspector);if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){detailResizing=false;lab_set_option("inspector_width",(int)inspectorSize);}}
        }
        if(detailResizing)inputBlocked=true;
        float target=(page==3?wsSelected>=0:detailOpen&&selected_index>=0)&&!ManagementPage()?inspectorSize:0;
        detailWidth=lab_option("reduce_motion")?target:Lerp(detailWidth,target,1-expf(-dt*21));if(fabsf(detailWidth-target)<0.5f)detailWidth=target;
        int top=page==1?235:headerHeight;
        Rectangle content={filterWidth,top,fmaxf(100,sw-detailWidth-filterWidth),sh-top-statusHeight};
        UploadImages();LoginTrimTextures();if(page==5)LoginPaletteUpdate();int transparency=uiSliderDrag==0?roundf(opacityDraft*100):lab_option("window_transparency");uiCanvasActive=!simple && transparency>0;
        if(!uiCanvasActive&&uiCanvas.id){UnloadRenderTexture(uiCanvas);uiCanvas=(RenderTexture2D){0};}
        if(uiCanvasActive&&(uiCanvas.texture.width!=sw||uiCanvas.texture.height!=sh)){if(uiCanvas.id)UnloadRenderTexture(uiCanvas);uiCanvas=LoadRenderTexture(sw,sh);}
        BeginDrawing();if(uiCanvasActive)BeginTextureMode(uiCanvas);rlSetBlendFactorsSeparate(RL_SRC_ALPHA,RL_ONE_MINUS_SRC_ALPHA,RL_ONE,RL_ONE_MINUS_SRC_ALPHA,RL_FUNC_ADD,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM_SEPARATE);ClearBackground(uiCanvasActive?BLANK:AppTheme.bg);DrawBackdrop(sw,sh);
        if(page==5)LoginWorkspace((Rectangle){4,headerHeight+8,sw-8,sh-headerHeight-statusHeight-16});
        else if(page==4)IntegrationsBody((Rectangle){4,headerHeight+8,sw-8,sh-headerHeight-statusHeight-16});
        else if(page==2)SettingsBody((Rectangle){(sw-fminf(1024,sw-32))/2,headerHeight+8,fminf(1024,sw-32),sh-headerHeight-statusHeight-16});
        else{
            if(page==3){if(filtersOpen)WorkshopFilters((Rectangle){0,top,filterWidth,sh-top-statusHeight});WorkshopGrid(content);if(detailWidth>1)WorkshopInspector((Rectangle){sw-detailWidth,top,detailWidth,sh-top-statusHeight});}
            else{
                if(filtersOpen)FiltersPanel((Rectangle){0,top,filterWidth,sh-top-statusHeight});
                bool footer=page==0&&(LibraryView()==CLASSIC||libraryTotal>50);
                Rectangle gallery={content.x,content.y,content.width,content.height-(footer?48:0)};
                if(LibraryView()==CLASSIC)Grid(gallery,count,indices,dt);
                else LibraryWorkspace(gallery,count,indices,dt);
                if(footer){int per=lab_option("page_size");if(!per)per=100;int pages=fmaxf(1,ceilf(libraryTotal/(float)per));int move=PageFooter(content,libraryPage,pages,false);if(move){libraryPage=move==2?1:libraryPage+move;g_scroll.y=g_smoothScrollY=0;}}if(detailWidth>1)Inspector((Rectangle){sw-detailWidth,top,detailWidth,sh-top-statusHeight});}
        }
        if(filterWidth>1)ThemePanel((Rectangle){filterWidth-2,top+(sh-top-statusHeight)/2-24,4,48},1,8,filterResizing?AppTheme.border:muted);
        if(detailWidth>1){float dx=sw-detailWidth;ThemePanel((Rectangle){dx-2,top+(sh-top-statusHeight)/2-24,4,48},1,8,detailResizing?AppTheme.border:muted);}
        PageEntrance((Rectangle){0,top,sw,sh-top-statusHeight},page,false);
        Header(sw,top);StatusBar(sw,sh);if(!simple){if(CyberTheme())CyberInterfaceFX(sw,sh);ThemeWindowTrim(sw,sh);}Modals(sw,sh);TransitionPreview();SwitcherPreview();AnimationCustomization();ChoiceOverlay();DrawHint(sw,sh);EndBlendMode();if(uiCanvasActive){EndTextureMode();ClearBackground(BLANK);BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);DrawTexturePro(uiCanvas.texture,(Rectangle){0,0,sw,-sh},(Rectangle){0,0,sw,sh},(Vector2){0},0,WHITE);EndBlendMode();}EndDrawing();
        // Capture the application's framebuffer, independent of desktop occlusion.
        const char* captureDirectory=getenv("WALLPAPER_LAB_UI_CAPTURE");if(captureDirectory){
            static int capturedLanguage=-1;int language=lab_option("language");
            if(GetTime()>1&&capturedLanguage!=language){Image shot=LoadImageFromScreen();ExportImage(shot,TextFormat("%s/locale-%d.png",captureDirectory,language));UnloadImage(shot);capturedLanguage=language;}
        }
        // Opt-in state evidence for isolated desktop interaction tests.
        stateClock+=dt;const char* stateOutput=getenv("WALLPAPER_LAB_UI_STATE");
        if(stateOutput&&stateClock>0.1f){stateClock=0;char temporary[4096];snprintf(temporary,sizeof(temporary),"%s.tmp.%d",stateOutput,getpid());FILE* f=fopen(temporary,"w");if(f){fprintf(f,"{\"page\":%d,\"detail\":%s,\"selection\":%d,\"results\":%d,\"settings\":%s,\"delete_confirmation\":%s,\"recording\":%s}\n",page,detailOpen?"true":"false",selected_index,count,settingsOpen?"true":"false",deleteIndex>=0?"true":"false",recordingKey?"true":"false");fclose(f);rename(temporary,stateOutput);FILE* style=fopen(TextFormat("%s.style",stateOutput),"w");if(style){fprintf(style,"{\"search_focus\":%s,\"search_count\":%d,\"search_cursor\":%d,\"search_anchor\":%d,\"applying\":%s,",isSearching?"true":"false",searchBufferCount,searchEdit.cursor,searchEdit.anchor,applying?"true":"false");fprintf(style,"\"transition_preview\":%s,\"switcher_preview\":%s,\"customize\":%d,\"transparency\":%d,",transitionPreview?"true":"false",switcherPreview?"true":"false",animationCustomize,lab_option("window_transparency"));fprintf(style,"\"display_popup\":%s,\"light\":%s,\"fps\":%d,\"creator_ms\":%.3f,\"language_menu\":%s,",displayPopup?"true":"false",lab_option("light_theme")?"true":"false",GetFPS(),creatorTimeMs,languageMenu?"true":"false");fprintf(style,"\"login_enabled\":%s,\"login_busy\":%s,\"integrations_visible\":%s,\"caelestia_enabled\":%s,",lab_login_enabled()?"true":"false",lab_login_busy()?"true":"false",IntegrationsEnabled()?"true":"false",lab_option("caelestia_enabled")?"true":"false");fprintf(style,"\"theme\":%d,\"design\":%d,\"language\":%d,\"font\":%d,\"font_revision\":%d,\"settings_tab\":%d,\"scanning\":%s,\"font_menu\":%s,\"shortcut\":\"%s\"}\n",lab_option("ui_theme"),lab_option("ui_design"),lab_option("language"),lab_font_selected(),lab_font_revision(),settingsTab,scanning?"true":"false",fontMenu?"true":"false",lab_shortcut());fclose(style);}}
        // Publish complete geometry snapshots even when the gallery spans many pages.
        FILE* geometry=fopen(temporary,"w");if(geometry){LibraryGridLayout layout=library_grid_layout(content.width,GalleryWidth());fprintf(geometry,"{\"filter_width\":%.1f,\"detail_width\":%.1f,\"tile\":%.1f,\"columns\":%d,\"groups\":{",filterWidth,detailWidth,layout.tile,layout.columns);
            for(int n=0;n<6;n++)fprintf(geometry,"%s\"%d\":[%.1f,%.1f]",n?",":"",n,resolutionHeaders[n].x+resolutionHeaders[n].width/2,resolutionHeaders[n].y+18);
            fprintf(geometry,"},\"resolutions\":{");bool comma=false;
            for(int n=0;n<64;n++)if(resolutionRows[n].width>0){fprintf(geometry,"%s\"%d\":[%.1f,%.1f]",comma?",":"",n,resolutionRows[n].x+resolutionRows[n].width/2,resolutionRows[n].y+25);comma=true;}
            CustomizationGeometry(geometry);fprintf(geometry,",\"mouse\":[%d,%d],\"drag_axis\":%d,\"offset\":[%.3f,%.3f],\"position\":[[%.1f,%.1f,%.1f],[%.1f,%.1f,%.1f]],\"center\":[%.1f,%.1f]}\n",GetMouseX(),GetMouseY(),placementAxis,placementX,placementY,placementTracks[0].x,placementTracks[0].y+2,placementTracks[0].width,placementTracks[1].x,placementTracks[1].y+2,placementTracks[1].width,placementReset.x+placementReset.width/2,placementReset.y+17);if(!fclose(geometry))rename(temporary,TextFormat("%s.geometry",stateOutput));}}

        if(uiTest&&!applying&&GetTime()-smokeStart>2+smokeStage*1.2){
            const char* out=getenv("WALLPAPER_LAB_TEST_OUTPUT");if(out){Image shot=LoadImageFromScreen();ExportImage(shot,TextFormat("%s/view-%d.png",out,smokeStage));UnloadImage(shot);}
            smokeStage++;
            if(smokeStage==1&&wallpaper_count)SelectItem(lab_current()>=0?lab_current():0,0);
            else if(smokeStage==2)filtersOpen=true;
            else if(smokeStage==3){filtersOpen=false;ChangePage(1);}
            else if(smokeStage==4){settingsOpen=true;settingsTab=2;}
            else if(smokeStage==5){settingsTab=0;}
            else if(smokeStage==6){settingsTab=1;}
            else if(smokeStage==7){settingsOpen=false;ChangePage(2);settingsTab=3;}
            else if(smokeStage==8){ChangePage(0);lab_set_option("light_theme",1);detailOpen=false;}
            else if(smokeStage==9&&wallpaper_count){SelectItem(0,0);}
            else if(smokeStage==10&&wallpaper_count){filtersOpen=true;resolutionGroups[0]=resolutionGroups[1]=true;}
            else if(smokeStage==11&&wallpaper_count){RequestDelete(0);}
            else break;
        }
    }
    if(uiTest&&getenv("WALLPAPER_LAB_TEST_APPLY")){
        const char* out=getenv("WALLPAPER_LAB_TEST_OUTPUT");if(out){FILE* f=fopen(TextFormat("%s/persistent-window.json",out),"w");if(f){fprintf(f,"{\"applied\":%s,\"frames_after_apply\":%d}\n",smokeApplySucceeded?"true":"false",smokeFramesAfterApply);fclose(f);}}
    }
    WorkshopCleanup();if(uiCanvas.id)UnloadRenderTexture(uiCanvas);if(transitionCanvas.id)UnloadRenderTexture(transitionCanvas);if(transitionShader.id)UnloadShader(transitionShader);for(int n=0;n<1024;n++){if(shapedCache[n].texture.id)UnloadTexture(shapedCache[n].texture);free(shapedCache[n].text);}if(backdropShader.id)UnloadShader(backdropShader);if(liveTexture.id)UnloadTexture(liveTexture);lab_shutdown();StopLoaders(loaders,4);
    for(int i=0;i<wallpaper_count;i++){if(atomic_load(&wallpapers[i].loaded))UnloadTexture(wallpapers[i].texture);if(atomic_load(&imagePending[i]))UnloadImage(pendingImages[i]);free(wallpapers[i].path);free(wallpapers[i].filename);}
    if(popupImageShader.id)UnloadShader(popupImageShader);
    if(iconAtlasTarget.id)UnloadRenderTexture(iconAtlasTarget);
    if(cyberCity.id)UnloadRenderTexture(cyberCity);if(appBackgroundTexture.id)UnloadTexture(appBackgroundTexture);if(backgroundPreview.id)UnloadRenderTexture(backgroundPreview);UnloadTexture(appIconTexture);LoginShutdown();CloseWindow();return smokeApplyStarted&&(!smokeApplySucceeded||smokeFramesAfterApply<30)?1:0;
}
