#include "login_config.hpp"
#include "login_canvas.hpp"
#include "preferences.hpp"
#include "../vendor/engine/src/WallpaperEngine/Render/Helpers/WallpaperPlacement.h"
#include <iostream>
#include <fstream>
#include <unistd.h>
using namespace lab;using namespace lab::login;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class F>void rejects(F fn){bool rejected=false;try{fn();}catch(...){rejected=true;}check(rejected,"Invalid configuration accepted");}
int main(){
 auto root=fs::temp_directory_path()/("lab-login-"+std::to_string(getpid()));setenv("XDG_CONFIG_HOME",(root/"config").c_str(),1);setenv("XDG_STATE_HOME",(root/"state").c_str(),1);
 try{
  auto d=defaults();check(!d["enabled"],"Login must be opt-in");
  {
   auto saved=d;saved["mode"]="span";saved["ui_primary"]="DP-2";saved["outputs"]={"DP-1","DP-2"};
   saved["display_layout"]={{"basis","pixels"}};
   json rows=json::array({{{"name","DP-1"},{"width",1920},{"height",1080},{"dpmsStatus",true}},
                          {{"name","DP-2"},{"width",2560},{"height",1440},{"x",1920},{"dpmsStatus",false}}});
   auto session=saved;configureLoginDisplays(session,rows);
   check(session["ui_primary"]=="DP-1"&&session["outputs"]==saved["outputs"]&&session["render_layout"].size()==2,"Standby hid the form or dropped a wallpaper");
   session=saved;session["ui_primary"]="DP-1";session["ui_outputs"]="secondary";configureLoginDisplays(session,rows);
   check(session["ui_outputs"]=="primary"&&session["ui_primary"]=="DP-1","Secondary-only login inaccessible");
   session=saved;configureLoginDisplays(session,json::array());
   check(session["outputs"]==saved["outputs"]&&session["ui_primary"]=="DP-2","Empty probe lost saved outputs");
   rows[1]["dpmsStatus"]=true;session=saved;configureLoginDisplays(session,rows);
   check(session["ui_primary"]=="DP-2"&&session["outputs"]==saved["outputs"],"Recovered display did not get the form");
   rows[1]["disabled"]=true;session=saved;configureLoginDisplays(session,rows);
   check(session["ui_primary"]=="DP-1"&&session["outputs"].size()==2&&!session.contains("render_layout"),"Disabled monitor lost its subscription or received the form");
   rows[1]["disabled"]=false;
   saved["monitors"]=rows;
   session=saved;configureLoginDisplays(session,json::array({rows[1]}));
   check(session["ui_primary"]=="DP-2"&&session["outputs"]==json::array({"DP-2","DP-1"}),"Late left monitor lost its panorama subscription");
   check(session["render_layout"].size()==2&&session["render_layout"]["DP-1"][0]==0&&session["render_layout"]["DP-2"][0]==1920,"Late panorama lost saved coordinates");
   session=saved;session["mode"]="mirror";configureLoginDisplays(session,json::array({rows[1]}));
   check(session["outputs"]==json::array({"DP-2"}),"Changed non-span output selection");
  }
  for(int i=0;i<2;i++){auto old=d;old["template"]=i;old["widgets"]["calendar"]={{"enabled",true}};auto t=validate(old);check(!t.contains("template")&&!t["widgets"].contains("calendar"),"Retired presets/calendar were not migrated");auto p=draw(t,640,360,CanvasState{},1700000000);check(p.rgba.size()==640*360*4,"Native template raster size");for(size_t j=0;j<p.rgba.size();j+=4)for(int k=0;k<3;k++)check(p.rgba[j+k]<=p.rgba[j+3],"Canvas is not premultiplied");}
  auto migrated=defaults();migrated["schema"]=2;migrated["show_welcome"]=false;migrated["widgets"]["media"]={{"enabled",true}};migrated["widgets"]["message"]={{"enabled",true}};migrated=validate(migrated);check(migrated["schema"]==3&&migrated["widgets"].size()==3&&!migrated["widgets"]["login"]["welcome_enabled"].get<bool>(),"Widget migration failed");
  auto snapped=snapPosition(d,0,.363,.141);check(std::abs(snapped[0]-.375)<.001&&std::abs(snapped[1]-.15)<.001,"Grid snap failed");
  CanvasState display;display.username="demo";std::tm morning{};morning.tm_hour=9;auto custom=d;custom["widgets"]["login"]["dynamic_welcome"]=true;auto early=greeting(custom,display,morning);morning.tm_hour=20;check(early!=greeting(custom,display,morning)&&early.find("demo")!=std::string::npos,"Dynamic greeting ignored time or username");
  for(auto type:{"digital","minimal","classic","rings"}){custom["widgets"]["clock"]["style"]=type;custom["widgets"]["clock"]["seconds"]=true;custom["widgets"]["clock"]["height"]=.3;auto migratedClock=validate(custom);check(!migratedClock["widgets"]["clock"].contains("style")&&migratedClock["widgets"]["clock"]["seconds"],"Retired clock style was not migrated");auto pixels=draw(migratedClock,640,360,display,1700000000);check(pixels.rgba.size()==640*360*4,"Clock style failed");}
  custom["source"]="keep-wallpaper";custom["profiles"]["keep-wallpaper"]={{"brightness",.2}};custom["mode"]="single";custom["fps"]=90;custom["widgets"]["date"]["font"]="Sans";auto reset=resetUi(custom,0);check(reset["widgets"]["date"]["font"]=="Sans"&&reset["widgets"]["clock"]==validate(defaults())["widgets"]["clock"],"Widget reset changed another widget");reset=resetUi(custom);for(auto key:{"source","profiles","mode","fps"})check(reset[key]==custom[key],"UI reset changed wallpaper/display settings");
  custom=validate(custom);custom["widgets"]["login"]["background_opacity"]=.31;custom["widgets"]["login"]["field_opacity"]=.42;custom["widgets"]["clock"]["opacity"]=.73;
  for(auto rgb:std::vector<std::array<unsigned char,12>>{{24,120,210,24,120,210,30,125,210,240,240,240},{250,249,240,250,249,240,250,249,240,250,249,240},{5,7,9,5,7,9,5,7,9,5,7,9},{255,255,255,0,0,0,255,0,255,0,255,0}}){
   auto palette=applyPalette(custom,rgb.data(),2,2);check(restoreColors(palette,colors(custom))==custom,"Palette changed non-color settings");
   auto color=palette["widgets"]["login"]["button_color"].get<std::string>();unsigned n=std::stoul(color.substr(1),nullptr,16);double luminance=0;for(int k=0;k<3;k++){double c=((n>>(16-k*8))&255)/255.;c=c<=.04045?c/12.92:std::pow((c+.055)/1.055,2.4);luminance+=c*(k==0?.2126:k==1?.7152:.0722);}double contrast=palette["widgets"]["login"]["button_text_color"]=="#000000"?(luminance+.05)/.05:1.05/(luminance+.05);check(contrast>=4.5,"Palette button contrast too low");
  }
  auto regional=validate(defaults());regional["widgets"]["clock"]["x"]=0;regional["widgets"]["clock"]["width"]=.4;regional["widgets"]["date"]["x"]=.5;regional["widgets"]["date"]["width"]=.4;unsigned char splitFrame[]={0,0,0,0,0,0,255,255,255,255,255,255};regional=applyPalette(regional,splitFrame,4,1);check(regional["widgets"]["clock"]["color"]=="#fafbff"&&regional["widgets"]["date"]["color"]=="#06080b","Widget region contrast ignored wallpaper position");
  auto retired=custom;retired["light"]=true;retired["auto_palette"]=true;retired=validate(retired);check(!retired.contains("light")&&!retired.contains("auto_palette")&&retired["widgets"]==custom["widgets"],"Retired palette changed existing styles");
  auto uiPreset=makePreset(custom,"Evening / UI",false);check(!uiPreset["data"].contains("source")&&!uiPreset["data"].contains("enabled"),"UI preset leaks wallpaper or activation");auto target=validate(defaults());target["source"]="another";target["fps"]=30;auto loaded=applyPreset(target,uiPreset,false);check(loaded["source"]=="another"&&loaded["fps"]==30&&loaded["widgets"]==custom["widgets"],"UI preset scope mismatch");
  savePreset(custom,"Evening / UI",false);savePreset(target,"Evening / UI",false);auto presets=listPresets(false);auto own=std::find_if(presets.begin(),presets.end(),[](auto& p){return p["name"]=="Evening / UI";});check(own!=presets.end()&&(*own)["data"]["widgets"]==target["widgets"],"Named preset update/persistence failed");check(fs::path((*own)["file"].get<std::string>()).parent_path()==presetDirectory(false),"Preset name escaped storage directory");
  rejects([&]{makePreset(custom,"  ",false);});rejects([&]{applyPreset(target,uiPreset,true);});rejects([&]{auto bad=uiPreset;bad["data"].erase("widgets");applyPreset(target,bad,false);});
  auto complete=makePreset(custom,"Full scene",true);Item presetItem;presetItem.path="keep-wallpaper";presetItem.type="scene";loaded=applyPreset(target,complete,true,{presetItem});check(loaded["source"]==custom["source"]&&loaded["profiles"]==custom["profiles"]&&loaded["widgets"]==custom["widgets"]&&loaded["enabled"]==target["enabled"],"Complete preset round trip failed");rejects([&]{applyPreset(target,complete,true,{});});
  // The button's effect is independent of the widget's shadow/extrusion.
  auto clean=validate(defaults());clean["widgets"]["clock"]["enabled"]=false;clean["widgets"]["date"]["enabled"]=false;auto renderButton=[&](const json& config){auto p=draw(config,1920,1080,display,1700000000);std::vector<unsigned char> region;for(int y=750;y<795;y++)for(int x=730;x<1180;x++)for(int c=0;c<4;c++)region.push_back(p.rgba[(y*1920+x)*4+c]);return region;};
  auto flat=renderButton(clean);clean["widgets"]["login"]["effect"]="extrude";clean["widgets"]["login"]["effect_depth"]=10;check(renderButton(clean)==flat,"Button inherited widget extrusion");clean["widgets"]["login"]["button_effect"]="extrude";clean["widgets"]["login"]["button_effect_depth"]=8;check(renderButton(clean)!=flat,"Button effect cannot be edited");
  display.sessions={"One","Two"};display.menuOpen=true;auto menu=sessionMenuRect(custom,2);check(hit(custom,menu[0]+.01,menu[1]+menu[3]*.75,&display)==101,"Session dropdown hit mismatch");
  Item web{"web","Audio Visualizer","web","","/unused",""};check(!supported(web)&&unsupportedReason(web).find("HTML")!=std::string::npos,"Web reason incorrectly attributed to audio");web.type="scene";check(supported(web),"Audio visualizer title rejected a scene");
  rejects([&]{auto t=d;t["mode"]="stretch";validate(t);});rejects([&]{auto t=d;t["fps"]=0;validate(t);});rejects([&]{auto t=d;t["accent"]="#ggffff";validate(t);});rejects([&]{auto t=d;t["widgets"]["clock"]["size"]=-1;validate(t);});
  d["widgets"]["login"]={{"enabled",false},{"x",.95},{"y",.95},{"width",.02},{"height",.02},{"size",20}};d=validate(d);check(d["widgets"]["login"]["enabled"]&&d["widgets"]["login"]["width"]>=.2,"Required login controls disappeared");auto rect=widgetRect(d,2);check(rect[0]+rect[2]<=1&&rect[1]+rect[3]<=1,"Widget escaped monitor");check(hit(d,rect[0]+rect[2]/2,rect[1]+rect[3]*.75)==3,"Login button hit test");
  auto project=root/"local";fs::create_directories(project);{std::ofstream image(project/"picture.ppm");image<<"P3\n1 1\n255\n30 40 50\n";}writeJson(project/"project.json",{{"type","web"},{"lab_media_file","picture.ppm"}});
  Item item{"local","Local","image","",project.string(),""};item.origin="local";d["source"]=item.path;d["profiles"][item.path]={{"x",.35},{"zoom",.8},{"brightness",.2}};save(d);check(load()["profiles"]==d["profiles"],"Login settings persistence");
  item.variants.push_back({1920,1080,"resolution","native","1920 × 1080"});d["variants"][item.path]={{"property","resolution"},{"value","native"}};
  auto desktopProfile=json{{"position",{{"x",-.7},{"y",.5},{"zoom",2}}},{"properties",{{"customspeed",1.25}}}};
  writeJson(configDir()/"wallpaper_profiles.json",{{item.path,desktopProfile}});
  setenv("DESKTOP_SESSION","hyprland-uwsm",1);auto file=prepare(d,item,{{"language","it"}},{"DP-1","DP-2"});auto p=readJson(file);check(p["session"]=="hyprland-uwsm.desktop"&&!p["username"].get<std::string>().empty(),"Initial session hint missing");check(readJson(fs::path(p["project"].get<std::string>())/"project.json")["type"]=="video","Local image used web wrapper");auto saved=readJson(p["profile_file"].get<std::string>())[item.path];check(saved["position"]["x"]==.35&&saved["position"]["zoom"]==.8&&saved["image"]["brightness"]==.2&&saved["properties"]["customspeed"]==1.25,"Renderer profile shape");
  check(saved["variant"]==d["variants"][item.path],"Login resolution variant was not exported independently");
  setenv("WALLPAPER_LAB_PROFILE_FILE",p["profile_file"].get<std::string>().c_str(),1);setenv("WALLPAPER_LAB_PROJECT",item.path.c_str(),1);unsetenv("WALLPAPER_LAB_LIVE_FILE");
  auto position=WallpaperEngine::Render::Helpers::WallpaperPlacement::configured();check(std::abs(position.x-.35)<.001&&std::abs(position.zoom-.8)<.001,"Renderer polled the desktop placement instead of the login placement");check(loadPlacements()[item.path]==desktopProfile,"Desktop profile changed");
  // Import is a snapshot, targets the selected image/output and never edits desktop data.
  item.properties={{"customspeed",{{"type","slider"},{"min",0},{"max",5}}}};
  auto desktopCopy=loadPlacements();desktopCopy[item.path]["image"]={{"brightness",-.2},{"hue",40},{"flip_x",1}};desktopCopy[item.path]["variant"]={{"property","resolution"},{"value","native"}};
  auto copied=copyLibrarySettings(d,item,desktopCopy);auto copiedImage=imageProfile(copied);check(copiedImage["x"]==-.7&&copiedImage["zoom"]==2&&copiedImage["brightness"]==-.2&&copiedImage["hue"]==40&&copiedImage["flip_x"]==1,"Library adjustments were not copied");
  check(copied["widgets"]==d["widgets"]&&copied["mode"]==d["mode"]&&copied["fps"]==d["fps"]&&copied["ui_outputs"]==d["ui_outputs"]&&loadPlacements()[item.path]==desktopProfile,"Copy changed UI/display/desktop settings");
  check(copied["variants"][item.path]==desktopCopy[item.path]["variant"],"Copied resolution missing");
  auto changedLibrary=desktopCopy;changedLibrary[item.path]["properties"]["customspeed"]=4;check(projectProfile(copied,item.path,changedLibrary)["properties"]["customspeed"]==1.25,"Import was a live link instead of a snapshot");
  auto copiedPrepared=readJson(prepare(copied,item,json::object(), {"DP-1"}));auto exported=readJson(copiedPrepared["profile_file"].get<std::string>())[item.path];check(exported["position"]["zoom"]==2&&exported["image"]["brightness"]==-.2&&exported["properties"]["customspeed"]==1.25,"Copied settings did not reach native rendering");
  auto fullCopy=makePreset(copied,"Copied scene",true);check(applyPreset(d,fullCopy,true,{item})["project_profiles"]==copied["project_profiles"],"Complete preset lost copied project options");fullCopy["data"].erase("project_profiles");check(applyPreset(copied,fullCopy,true,{item})["project_profiles"].empty(),"Legacy complete preset inherited unrelated snapshots");
  auto singleCopy=copied;singleCopy["mode"]="single";singleCopy["output"]="DP-1";singleCopy["wallpapers"]={{"DP-1",item.path},{"DP-2",item.path}};singleCopy["output_profiles"]["DP-2"][item.path]={{"zoom",1.4}};auto singleBefore=singleCopy;
  singleCopy["resolutions"][item.path]["render_limits"]["DP-2"]="800x600";
  desktopCopy[item.path]["render_limits"]["DP-1"]="1280x720";
  singleCopy=copyLibrarySettings(singleCopy,item,desktopCopy);
  check(singleCopy["resolutions"][item.path]["render_limits"]["DP-1"]=="1280x720"&&
        singleCopy["resolutions"][item.path]["render_limits"]["DP-2"]=="800x600","Copy leaked render limits across outputs");
  check(imageProfile(singleCopy,"DP-1")["zoom"]==2&&singleCopy["output_profiles"]["DP-2"]==singleBefore["output_profiles"]["DP-2"],"Copy leaked image adjustments to another monitor");
  auto defaultCopy=copyLibrarySettings(copied,item,json::object());check(imageProfile(defaultCopy)["brightness"]==0&&imageProfile(defaultCopy)["zoom"]==1&&!defaultCopy["variants"].contains(item.path),"Default library settings left stale login edits");
  auto args=renderArguments(p);
  check(std::count(args.begin(),args.end(),"--noautomute")==1,"Greeter must not wait for desktop playback detection");
  check(std::find(args.begin(),args.end(),"resolution=native")!=args.end(),"Selected resolution was not passed to the renderer");check(std::find(args.begin(),args.end(),"customspeed=1.25")!=args.end(),"Scene creator property missing");check(std::find(args.begin(),args.end(),"--screen-span")!=args.end(),"Panoramic outputs missing");p["mode"]="mirror";args=renderArguments(p);check(std::count(args.begin(),args.end(),"--screen-root")==2,"Mirror outputs missing");check(readJson(project/"project.json")["type"]=="web","Original desktop project changed");
  auto second=project.parent_path()/"second";fs::create_directories(second);writeJson(second/"project.json",{{"type","video"},{"file","test.mp4"}});Item other{"second","Second","video","",second.string(),""};other.origin="local";
  d["mode"]="single";d["output"]="DP-1";d["wallpapers"]={{"DP-1",item.path},{"DP-2",other.path}};d["output_profiles"]["DP-2"][other.path]={{"brightness",-.3},{"zoom",1.7}};
  d["resolutions"][other.path]["render_limits"]["DP-2"]="800x600";
  json prefs; prefs["render_limits"]["DP-1"]="1280x720";
  auto inherited=readJson(prepare(d,item,prefs,{"DP-1","DP-2"},{item,other}));
  check(!inherited.contains("resolutions")&&inherited["render_limit"]=="1280x720","Login did not inherit the display default");
  check(inherited["prepared_wallpapers"]["DP-2"]["render_limit"]=="800x600","Independent output resolution missing");
  auto window=renderArguments(inherited,true);
  check(std::find(window.begin(),window.end(),"1280x720")!=window.end(),"Windowed login cap missing");
  d["resolutions"][item.path]["render_limits"]["DP-1"]="original";
  auto original=readJson(prepare(d,item,prefs,{"DP-1","DP-2"},{item,other}));
  check(original["render_limit"]=="","Original did not bypass the resolution limit");
  auto completeResolution=makePreset(d,"Resolution",true);
  check(applyPreset(defaults(),completeResolution,true,{item,other})["resolutions"]==d["resolutions"],"Complete preset lost limits");
  check(!makePreset(d,"Interface",false)["data"].contains("resolutions"),"UI preset leaked limits");
  auto independent=readJson(prepare(d,item,json::object(),{"DP-1","DP-2"},{item,other}));args=renderArguments(independent);check(std::find(args.begin(),args.end(),second.string())!=args.end(),"Second wallpaper missing from renderer arguments");check(independent["prepared_wallpapers"]["DP-2"]["image_profile"]["brightness"]==-.3&&imageProfile(d,"DP-1")["brightness"]==.2,"Per-output profiles leaked");
  d["mode"]="span";check(sourceFor(d,"DP-2")==item.path,"Panorama used a per-output override");
  writeJson(project/"project.json",{{"type","web"},{"lab_media_file","../outside"}});rejects([&]{prepare(d,item,json::object(),{"DP-1"});});
  fs::remove_all(root);std::cout<<"Native base UI, profiles, bounds, opt-in persistence, local-media isolation and monitor arguments passed\n";
 }catch(...){fs::remove_all(root);throw;}
}
