#include "WallpaperEngine/Render/Helpers/VisibleFullscreen.h"
#include "WallpaperEngine/Render/Helpers/RenderQuality.h"
#include <iostream>
#include <stdexcept>
using nlohmann::json;
using WallpaperEngine::Render::Helpers::visibleFullscreen;
void check(bool value){if(!value)throw std::runtime_error("fullscreen visibility policy failed");}
int main(){
 auto monitors=json::parse(R"([{"id":0,"name":"DP-1","activeWorkspace":{"name":"1"},"specialWorkspace":{"name":""}},{"id":1,"name":"DP-2","activeWorkspace":{"name":"2"},"specialWorkspace":{"name":"special:test"}}])");
 auto clients=json::parse(R"([{"monitor":0,"workspace":{"name":"1"},"fullscreen":2,"mapped":true,"hidden":false,"class":"game","focusHistoryID":1},{"monitor":1,"workspace":{"name":"2"},"fullscreen":2,"mapped":true,"hidden":false,"class":"other","focusHistoryID":0}])");
 auto any=[](bool,const std::string&){return true;};
 auto active=[](bool focused,const std::string&){return focused;};
 auto filtered=[](bool,const std::string& app){return app!="game";};
 check(visibleFullscreen(monitors,clients,{"DP-1"},any));
 check(!visibleFullscreen(monitors,clients,{"DP-1"},active));
 check(visibleFullscreen(monitors,clients,{"DP-2"},active));
 check(!visibleFullscreen(monitors,clients,{"DP-1"},filtered));
 check(visibleFullscreen(monitors,clients,{"DP-1","DP-2"},any));
 clients[0]["workspace"]["name"]="hidden";
 check(!visibleFullscreen(monitors,clients,{"DP-1"},any));
 check(!visibleFullscreen(monitors,clients,{"DP-1","DP-2"},any));
 check(visibleFullscreen(monitors,clients,{},any));
 clients[1]["workspace"]["name"]="special:test";
 check(visibleFullscreen(monitors,clients,{"DP-2"},any));
 monitors[1]["specialWorkspace"]["name"]="";
 check(!visibleFullscreen(monitors,clients,{"DP-2"},any));
 clients[0]["workspace"]["name"]="1";clients[0]["fullscreen"]=1;
 check(!visibleFullscreen(monitors,clients,{"DP-1"},any));
 clients[0]["fullscreen"]=2;clients[0]["hidden"]=true;
 check(!visibleFullscreen(monitors,clients,{"DP-1"},any));
 clients[0]["hidden"]=false;clients[0]["mapped"]=false;
 check(!visibleFullscreen(monitors,clients,{"DP-1"},any));
 using WallpaperEngine::Render::Helpers::coveredDesktop;
 using WallpaperEngine::Render::Quality::sceneScale;
 check(sceneScale(7680,2160,1920,1080)==0.25);
 check(sceneScale(5120,1440,1920,1080)==0.375);
 check(sceneScale(1280,720,1920,1080)==1);
 check(sceneScale(1920,1080,0,0)==1);
 auto screens=json::parse(R"([{"id":0,"name":"A","activeWorkspace":{"name":"1"},"specialWorkspace":{"name":""},"width":2000,"height":1200,"scale":2,"x":-1000,"y":0},{"id":1,"name":"B","width":600,"height":1000,"transform":1,"scale":1,"x":0,"y":0,"activeWorkspace":{"name":"2"},"specialWorkspace":{"name":"special:test"}}])");
 auto windows=json::parse(R"([{"monitor":0,"workspace":{"name":"1"},"mapped":true,"at":[-1020,0],"size":[450,600],"focusHistoryID":0},{"monitor":0,"workspace":{"name":"1"},"mapped":true,"at":[-570,0],"size":[420,600]}])");
 check(coveredDesktop(screens,windows,{"A"},any));
 check(!coveredDesktop(screens,windows,{"A"},active));
 check(!coveredDesktop(screens,windows,{"A","B"},any));
 windows[1]["at"]={-600,0};
 check(!coveredDesktop(screens,windows,{"A"},any)); // 82% after overlap
 windows[1]["at"]={-570,0};windows[1]["hidden"]=true;
 check(!coveredDesktop(screens,windows,{"A"},any));
 windows[1]["hidden"]=false;windows[1]["workspace"]["name"]="3";
 check(!coveredDesktop(screens,windows,{"A"},any));
 windows[1]["pinned"]=true;
 windows.push_back(json::parse(R"({"monitor":1,"workspace":{"name":"special:test"},"mapped":true,"at":[0,0],"size":[900,600]})"));
 check(coveredDesktop(screens,windows,{"A","B"},any));
 check(!coveredDesktop(screens,windows,{"A","B","C"},any));
 check(!coveredDesktop(screens,windows,{},any));
 screens[1]["specialWorkspace"]["name"]="";
 check(!coveredDesktop(screens,windows,{"A","B"},any));
 std::cout<<"Visible/hidden workspaces, output coverage, focus and exclusions passed\n";
}
