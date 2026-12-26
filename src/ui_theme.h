#pragma once
#include "theme_catalog.h"
#include "ui_motion.h"
static Shader backdropShader;
static int backdropResolution,backdropTime,backdropStyle,backdropBase,backdropAccent,backdropAlpha;
static float themeRoundness=1,uiSurfaceAlpha=1,themeTransparencyPreview=-1;
static int themeId=0,themeDesignOverride=-1;
static int ActiveThemeDesign(void){return themeDesignOverride>=0?themeDesignOverride:lab_option("ui_design");}
static int ActiveBackgroundPreset(void){return themeDesignOverride>=0?0:lab_option("app_background_preset");}
static Color ThemeHex(unsigned int rgb){return (Color){rgb>>16,(rgb>>8)&255,rgb&255,255};}
#include "strawberry_ui.h"
#include "cyber_ui.h"
#include "pixel_ui.h"
static void ApplyTheme(void){
 themeId=lab_option(themeDesignOverride>=0?"switcher_palette":"ui_theme");if(themeId<0||themeId>=LAB_THEME_COUNT)themeId=0;// Compute contrast only on a palette change.
 static int resolvedId=-1;static LabTheme resolved;
 if(resolvedId!=themeId){resolved=LabResolvedPalette(themeId,labThemes[themeId].light);resolvedId=themeId;}
 const LabTheme* t=&resolved;
 uiSurfaceAlpha=lab_option("simple_ui")?1:1-Clamp(themeTransparencyPreview>=0?themeTransparencyPreview:lab_option("window_transparency"),0,30)/100.f;
 AppTheme.bg=ThemeHex(t->bg);surface=ThemeHex(t->surface);AppTheme.text=ThemeHex(t->text);muted=ThemeHex(t->muted);AppTheme.border=ThemeHex(t->accent);themeRoundness=StrawberryTheme()?1.7f:t->radius;
 if(!StrawberryTheme()&&t->effect==7&&!lab_option("reduce_motion"))AppTheme.border=ColorFromHSV(IsWindowReady()?fmodf(GetTime()*10,360):215,.55f,1);
 control=ThemeHex(LabControlFace(*t));controlHover=ThemeHex(LabControlHover(*t));lineColor=ColorLerp(surface,AppTheme.text,t->light?.12f:.095f);
 AppTheme.bg.a=surface.a=control.a=controlHover.a=roundf(uiSurfaceAlpha*255);AppTheme.idle=control;AppTheme.hover=controlHover;
}
// Keep the corner radius in logical pixels for both wide rows and narrow tools.
static float Corners(Rectangle r,float px){
 return Clamp(2*px/fmaxf(1,fminf(r.width,r.height)),0,1);
}
static Color AccentInk(void){
 return ThemeHex(LabAccentInk(labThemes[themeId]));
}
static Color DangerInk(void){
 return labThemes[themeId].light?ThemeHex(0xac2341):ThemeHex(0xff9199);
}
static void SurfaceShadow(Rectangle r,float radius){
 if(lab_option("simple_ui"))return;
 for(int i=3;i>0;i--){
  float a=i*3;
  Rectangle layer={r.x-a,r.y-a*.35f,r.width+a*2,r.height+a*2};
  DrawRectangleRounded(layer,Corners(layer,radius+a),10,Fade(BLACK,.065f));
 }
}
static void ThemePanel(Rectangle r,float roundness,int segments,Color color){
 if(CyberTheme()){CyberPanel(r,color);return;}
 if(PixelTheme()){PixelPanel(r,color);return;}
 if(DefaultTheme()){
  float curve=roundness>=1?1:Corners(r,r.height>130?14:r.height>50?10:7);
  DrawRectangleRounded(r,curve,segments,color);
  if(r.width>28&&r.height>24)DrawRectangleRoundedLinesEx(r,curve,segments,1,Fade(AppTheme.text,r.height>130?.105f:.06f));
  return;
 }
 if(StrawberryTheme()){
  DrawRectangleRounded(r,Corners(r,r.height>80?16:9),segments,color);
  if(r.width>90&&r.height>28)DrawRectangleRoundedLinesEx(r,Corners(r,r.height>80?16:9),segments,1,Fade(AppTheme.border,.25f));
  if(r.width>400&&r.height>220)BerryLace(r.x+22,r.y+1,r.width-44);
  return;
 }
 float radius=Clamp(roundness*themeRoundness,0,1);int effect=labThemes[themeId].effect;
 if((effect==1||(effect==3&&!lab_option("light_theme"))||effect==6||effect==7)&&r.width>28&&r.height>24){
  for(int n=3;n>0;n--)DrawRectangleRoundedLinesEx((Rectangle){r.x-n,r.y-n,r.width+2*n,r.height+2*n},radius,segments,1,Fade(AppTheme.border,.035f));
 }
 if(effect==11){DrawRectangleRec(r,color);DrawRectangleLinesEx(r,1,Fade(AppTheme.border,.38f));if(r.width>400&&r.height>250){for(int n=0;n<3;n++){DrawRectangle(r.x+5+n*6,r.y+5,4,4,Fade(AppTheme.border,.45f));}DrawRectangle(r.x+3,r.y+r.height-4,r.width-6,2,Fade(AppTheme.border,.15f));}}else DrawRectangleRounded(r,radius,segments,color);
 if((effect==1||(effect==3&&!lab_option("light_theme"))||effect==6||effect==7)&&r.width>28&&r.height>24){
  DrawRectangleRoundedLinesEx(r,radius,segments,1,Fade(AppTheme.border,.24f));
  if(r.width>400&&r.height>250){DrawRectangleGradientV(r.x+16,r.y+2,r.width-32,48,Fade(AppTheme.border,.065f),BLANK);float l=16;Color rim=Fade(AppTheme.border,.55f);DrawLineEx((Vector2){r.x+12,r.y+12+l},(Vector2){r.x+12,r.y+12},1.5f,rim);DrawLineEx((Vector2){r.x+12,r.y+12},(Vector2){r.x+12+l,r.y+12},1.5f,rim);DrawLineEx((Vector2){r.x+r.width-12-l,r.y+r.height-12},(Vector2){r.x+r.width-12,r.y+r.height-12},1.5f,rim);DrawLineEx((Vector2){r.x+r.width-12,r.y+r.height-12},(Vector2){r.x+r.width-12,r.y+r.height-12-l},1.5f,rim);if(effect==6)for(int y=r.y+45;y<r.y+r.height-35;y+=16)DrawRectangle(r.x+3,y,2,4,Fade(AppTheme.border,.38f));}
 }
 if(effect==2&&r.width>28&&r.height>24){DrawRectangleRoundedLinesEx(r,radius,segments,1,Fade(AppTheme.border,.22f));DrawLine(r.x+8,r.y+1,r.x+r.width-8,r.y+1,Fade(WHITE,.13f));}
 if(effect==10&&r.width>90&&r.height>34)DrawRectangleRoundedLinesEx(r,radius,segments,1,Fade(AppTheme.border,.12f));
}
static void ThemeButton(Rectangle r,Color color,bool textOnly){
 if(StrawberryTheme())BerryCookie(r,color);else if(PixelTheme())ArcadeButton(r,color);else ThemePanel(r,.22f,12,color);
 if(CyberTheme()&&textOnly&&r.width>70){DrawRectangle(r.x+6,r.y+8,2,fminf(12,r.height-16),Fade(CyberSecondary(),.65f));}
}
typedef struct {Rectangle face;float hover,press;} ButtonResponse;
static float PointerPress(Rectangle r,bool hot,bool held){
 bool tap=hot&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
 return UiPress(r,held,tap);
}
static ButtonResponse ButtonState(Rectangle hit,bool hot,bool held){
 return (ButtonResponse){hit,UiTween(hit,1,hot,.105f),PointerPress(hit,hot,held)};
}
static ButtonResponse ButtonFace(Rectangle hit,bool hot){
 ButtonResponse state=ButtonState(hit,hot,hot&&IsMouseButtonDown(MOUSE_BUTTON_LEFT));
 // Keep input, focus and caption layout fixed as the face yields slightly.
 if(!uiMotion.reduced&&state.press>0){
  if(PixelTheme())state.face.y+=roundf(state.press);
  else{
   float x=fminf(2,hit.width*.02f)*state.press,y=fminf(1,hit.height*.03f)*state.press;
   state.face=(Rectangle){hit.x+x,hit.y+y,hit.width-2*x,hit.height-2*y};
  }
 }
 return state;
}
static void DrawButtonResponse(ButtonResponse state,bool active){
 Rectangle r=state.face;
 float hover=state.hover,press=state.press;
 if(!active&&hover<=0&&press<=0)return;
 if(DefaultTheme()){
  float rim=active?.28f+.24f*hover:.52f*hover;
  DrawRectangleRoundedLinesEx(r,Corners(r,7),10,1,Fade(AppTheme.border,rim));
  if(press>0)DrawRectangleRounded(r,Corners(r,7),10,Fade(BLACK,.16f*press));
 }else if(CyberTheme()){
  Color edge=ColorLerp(AppTheme.border,CyberSecondary(),hover);
  DrawRectangle(r.x+8,r.y+r.height-2,r.width-16,2,Fade(edge,active?1:hover));
  if(press>0)DrawRectangleRounded(r,Corners(r,8),8,Fade(BLACK,.18f*press));
 }else if(StrawberryTheme()){
  float rim=active?.5f+.25f*hover:.75f*hover;
  DrawRectangleRoundedLinesEx((Rectangle){r.x+1,r.y+1,r.width-2,r.height-2},1,20,1.3f+.7f*hover,Fade(AppTheme.border,fmaxf(rim,.9f*press)));
  Color sheen=ColorLerp(WHITE,ThemeHex(0xc9974f),press);
  DrawRectangleRounded((Rectangle){r.x+5,r.y+4,r.width-10,r.height-8},1,20,Fade(sheen,fmaxf(hover*.2f,.15f*press)));
 }else if(PixelTheme()){
  bool round=ArcadeRoundButton(r);
  Color edge=ColorLerp(round?AppTheme.border:ArcadeCyan(),ThemeHex(0xffe500),hover);
  if(round){
   Vector2 c={r.x+r.width/2,r.y+r.height/2};float radius=fminf(r.width,r.height)/2-2;
   DrawRing(c,radius-1,radius,0,360,32,Fade(edge,active?1:hover));
   if(press>0)DrawCircleV(c,radius-3,Fade(BLACK,.32f*press));
  }else{
   DrawRectangleLinesEx((Rectangle){r.x+1,r.y+1,r.width-2,r.height-2},2,Fade(edge,active?1:hover));
   if(press>0){
    DrawRectangle(r.x+3,r.y+3,r.width-6,r.height-6,Fade(BLACK,.30f*press));
    DrawLine(r.x+4,r.y+3,r.x+r.width-4,r.y+3,Fade(AppTheme.border,press));
   }
  }
 }
}
static void ButtonFeedback(Rectangle r,bool hot,bool pressed,bool active){
 DrawButtonResponse(ButtonState(r,hot,pressed),active);
}
static void InitBackdrop(void){
 const char* fs="#version 330 core\nin vec2 fragTexCoord;out vec4 finalColor;uniform vec2 resolution;uniform float time,style,alpha;uniform vec3 base,accent;\n"
 "void main(){vec2 uv=gl_FragCoord.xy/resolution;float t=time*.04;float halo=exp(-length(uv-vec2(.15+.05*sin(t),.8))*4.)*.08+exp(-length(uv-vec2(.85,.2))*5.)*.035;vec3 c=base;"
 "if(style==1.||style==5.||style==7.){c+=accent*halo;float grid=(1.-smoothstep(0.,.7,abs(mod(gl_FragCoord.x,48.)-24.)))*(1.-uv.y)*.018;c+=accent*grid;}"
 "if(style==2.)c+=accent*halo*1.8+vec3(.025,.01,.04)*sin(uv.x*5.+uv.y*4.+t);"
 "if(style==11.){vec2 cell=floor(gl_FragCoord.xy/8.);float grid=step(.96,fract(sin(dot(cell,vec2(12.9898,78.233)))*43758.5453));c+=accent*grid*.025;}if(style==3.)c+=accent*halo*.7;if(style==4.||style==9.||style==10.)c+=accent*halo*.2;"
 "if(style==6.){vec2 p=mod(gl_FragCoord.xy,24.);float dotLed=(1.-smoothstep(.3,1.2,length(p-12.)))*.09;c+=accent*dotLed*(.6+.4*sin(time*.5+uv.x*5.));}"
 "finalColor=vec4(c,alpha);}";
 backdropShader=LoadShaderFromMemory(NULL,fs);backdropResolution=GetShaderLocation(backdropShader,"resolution");backdropTime=GetShaderLocation(backdropShader,"time");backdropStyle=GetShaderLocation(backdropShader,"style");backdropBase=GetShaderLocation(backdropShader,"base");backdropAccent=GetShaderLocation(backdropShader,"accent");backdropAlpha=GetShaderLocation(backdropShader,"alpha");
}
static Texture2D appBackgroundTexture;
static char appBackgroundLoaded[4096]="";
static bool DrawAppBackground(int w,int h){
 const char* path=lab_app_background();
 if(strcmp(path,appBackgroundLoaded)){
  if(appBackgroundTexture.id){UnloadTexture(appBackgroundTexture);appBackgroundTexture=(Texture2D){0};}
  snprintf(appBackgroundLoaded,sizeof(appBackgroundLoaded),"%s",path);
  if(*path){Image image=LoadImage(path);if(image.data){appBackgroundTexture=LoadTextureFromImage(image);UnloadImage(image);SetTextureFilter(appBackgroundTexture,TEXTURE_FILTER_BILINEAR);}}
 }
 if(!appBackgroundTexture.id)return false;
 float scale=fmaxf(w/(float)appBackgroundTexture.width,h/(float)appBackgroundTexture.height);
 Rectangle dst={(w-appBackgroundTexture.width*scale)/2,(h-appBackgroundTexture.height*scale)/2,appBackgroundTexture.width*scale,appBackgroundTexture.height*scale};
 DrawTexturePro(appBackgroundTexture,(Rectangle){0,0,appBackgroundTexture.width,appBackgroundTexture.height},dst,(Vector2){0},0,Fade(WHITE,uiSurfaceAlpha));
 DrawRectangle(0,0,w,h,Fade(AppTheme.bg,lab_option("light_theme")?.12f:.25f));return true;
}
static RenderTexture2D backgroundPreview;
static int previewTheme=-1,previewDesign=-1,previewPreset=-1;static char previewPath[4096]="";
static void DrawBackgroundPreview(Rectangle r){
 const char* path=lab_app_background();int preset=lab_option("app_background_preset"),design=lab_option("ui_design");
 if(!backgroundPreview.id||previewTheme!=themeId||previewDesign!=design||previewPreset!=preset||strcmp(path,previewPath)){
  if(!backgroundPreview.id)backgroundPreview=LoadRenderTexture(320,180);
  rlDisableScissorTest();BeginTextureMode(backgroundPreview);ClearBackground(AppTheme.bg);rlPushMatrix();rlScalef(.25f,.25f,1);
  if(!DrawAppBackground(1280,720)){if(CyberTheme())CyberCityArtwork(1280,720);else if(PixelTheme())PixelBackdrop(1280,720);else if(DefaultTheme())DefaultBackdrop(1280,720);else BerryBackdrop(1280,720);}
  rlPopMatrix();EndTextureMode();if(uiCanvasActive)rlEnableFramebuffer(uiCanvas.id);BeginScissorMode(inputClip.x,inputClip.y,inputClip.width,inputClip.height);
  previewTheme=themeId;previewDesign=design;previewPreset=preset;snprintf(previewPath,sizeof(previewPath),"%s",path);
 }
 ThemePanel(r,.1f,8,control);DrawTexturePro(backgroundPreview.texture,(Rectangle){0,0,320,-180},(Rectangle){r.x+2,r.y+2,r.width-4,r.height-4},(Vector2){0},0,WHITE);
}
static void DrawBackdrop(int width,int height){
 if(lab_option("simple_ui")){
  if(cyberCity.id){UnloadRenderTexture(cyberCity);cyberCity=(RenderTexture2D){0};}
  if(appBackgroundTexture.id){UnloadTexture(appBackgroundTexture);appBackgroundTexture=(Texture2D){0};appBackgroundLoaded[0]=0;}
  return; // ClearBackground already supplied the theme color.
 }
 if(DrawAppBackground(width,height))return;
 if(CyberTheme()){CyberBackdrop(width,height);return;}
 if(PixelTheme()){PixelBackdrop(width,height);return;}
 if(DefaultTheme()){DefaultBackdrop(width,height);return;}
 if(StrawberryTheme()){BerryBackdrop(width,height);return;}
 int effect=labThemes[themeId].effect;
 if(!effect||!backdropShader.id){DrawRectangle(0,0,width,height,AppTheme.bg);return;}
 Vector2 resolution={width,height};float time=lab_option("reduce_motion")?0:GetTime(),style=effect;float base[]={AppTheme.bg.r/255.f,AppTheme.bg.g/255.f,AppTheme.bg.b/255.f},accent[]={AppTheme.border.r/255.f,AppTheme.border.g/255.f,AppTheme.border.b/255.f};
 SetShaderValue(backdropShader,backdropResolution,&resolution,SHADER_UNIFORM_VEC2);SetShaderValue(backdropShader,backdropTime,&time,SHADER_UNIFORM_FLOAT);SetShaderValue(backdropShader,backdropStyle,&style,SHADER_UNIFORM_FLOAT);SetShaderValue(backdropShader,backdropBase,base,SHADER_UNIFORM_VEC3);SetShaderValue(backdropShader,backdropAccent,accent,SHADER_UNIFORM_VEC3);SetShaderValue(backdropShader,backdropAlpha,&uiSurfaceAlpha,SHADER_UNIFORM_FLOAT);BeginShaderMode(backdropShader);DrawRectangle(0,0,width,height,WHITE);EndShaderMode();
 if(effect==3||effect==2){for(int n=0;n<10;n++){float px=fmodf(n*173.3f+width*.13f+sinf(time*.2f+n)*24,width),py=fmodf(n*97.1f+time*(effect==3?8:3),height);DrawEllipse(px,py,effect==3?2.5f:1.4f,effect==3?1.3f:1.4f,Fade(AppTheme.border,lab_option("light_theme")?.12f:.1f));}}
}
static void ThemeWindowTrim(int sw,int sh){
 if(PixelTheme()){
  Color lights[]={ThemeHex(0xff2ba6),ArcadeCyan(),ThemeHex(0xffe500),ThemeHex(0x71ff28)};int phase=(int)(ArcadeTime()*2)%4;
  for(int x=8,n=0;x<sw-8;x+=16,n++){Color ink=lights[(n+phase)%4];DrawRectangle(x,2,9,3,ink);DrawRectangle(x,sh-5,9,3,ink);}return;
 }
 if(CyberTheme()){
  DrawLine(2,2,sw-2,2,Fade(AppTheme.border,.6f));
  for(int n=0;n<12;n++)DrawRectangle(sw-150+n*11,sh-4,6,2,Fade(n%3?AppTheme.border:CyberSecondary(),lab_option("reduce_motion")?.6f:.45f+.25f*sinf(GetTime()*2+n*.6f)));return;
 }

 if(StrawberryTheme()){DrawRectangleRoundedLinesEx((Rectangle){2,2,sw-4,sh-4},.02f,12,2,Fade(AppTheme.border,.4f));return;}
 int effect=labThemes[themeId].effect;if(!effect)return;
 if(effect==7){for(int x=0;x<sw;x+=8)DrawRectangle(x,0,8,2,ColorFromHSV(fmodf(x*360.f/sw+(lab_option("reduce_motion")?0:GetTime()*10),360),.6f,.9f));}
 else DrawRectangleRoundedLinesEx((Rectangle){1,1,sw-2,sh-2},effect==6||effect==11?.002f:.018f,12,effect==1||effect==3?1.5f:1,Fade(AppTheme.border,effect==1||effect==3?.48f:.2f));
}
// Plain Default styling is shared by the popup and all four previews.
static void SwitcherBackdrop(int w,int h,bool wave){
 Rectangle tray=wave?(Rectangle){0,h*.29f,w,h*.42f}:(Rectangle){0,0,w,h};
 DrawRectangleRounded(tray,Corners(tray,16),12,Fade(surface,.96f));
}
