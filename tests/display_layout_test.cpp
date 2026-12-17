#include <climits>
#include "displays.hpp"
#include "session_cache.hpp"
#include "render_resolution.hpp"
#include "WallpaperEngine/Render/Helpers/RenderQuality.h"
#include "WallpaperEngine/Render/Helpers/SpanGeometry.h"
#include <cmath>
#include "WallpaperEngine/Render/Helpers/WallpaperPlacement.h"
#include <iostream>
using namespace lab;
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F>void rejects(F f,const char* message){bool failed=false;try{f();}catch(...){failed=true;}require(failed,message);}
int main(){try{
    namespace placement=WallpaperEngine::Render::Helpers::WallpaperPlacement;
    auto zoomedOut=placement::parse(R"({"x":0,"y":0,"zoom":0.25})");
    float start=0,end=1;placement::zoomRange(start,end,zoomedOut.zoom);
    require(start==-1.5f&&end==2.5f,"zoom out UV range incorrect");
    require(placement::cropShift(2,1)==-.5f,"zoom out cannot be repositioned");
    rejects([]{placement::parse(R"({"x":0,"y":0,"zoom":0})");},"zero zoom accepted");
    rejects([]{placement::parse(R"({"x":0,"y":0,"zoom":-1})");},"negative scale accepted");
    auto labels=parseDisplays(json::array({{{"name","DP-1"},{"model",""},{"description","Display vendor model"},{"width",1920},{"height",1080}},{{"name","DP-2"},{"width",1920},{"height",1080}}}));
    require(labels[0].model=="Display vendor model"&&labels[1].model=="DP-2","monitor label fallbacks failed");
    auto pan=placement::parse("{\"x\":0.4,\"y\":-0.5}");
    require(std::abs(placement::shift(1,pan.x)+0.2)<0.00001,"positive horizontal pan must sample earlier pixels");
    require(placement::shift(-1,pan.y)==-0.25,"vertical flip did not preserve pan direction");
    rejects([]{placement::parse("{\"x\":2,\"y\":0}");},"out of range renderer position accepted");
    rejects([]{placement::parse("{\"x\":\"0\",\"y\":0}");},"nonnumeric renderer position accepted");
    auto source=json::array({
        {{"name","right"},{"model","QHD"},{"width",2560},{"height",1440},{"x",1920},{"y",0},{"scale",1},{"physicalWidth",600},{"physicalHeight",330}},
        {{"name","left"},{"width",1920},{"height",1080},{"x",0},{"y",0},{"physicalWidth",530},{"physicalHeight",300}}
    });
    auto data=parseDisplays(source);require(data.size()==2&&data[0].name=="left","connector ordering failed");
    {
        auto key=[](const auto& displays,int screen,const std::string& mode){
            return sessionKey(displays,screen,"fixture",{{"mode",mode}},json::object());
        };
        auto rotated=source;
        rotated[0]["transform"]=1;
        rotated[0]["scale"]=1.5;
        auto portrait=parseDisplays(rotated);
        require(portrait[1].logicalWidth==960 && portrait[1].height==2560,"rotated logical output");
        require(key(portrait,1,"mirror")!=key(data,1,"mirror"),"rotated cache accepted");
        require(key(portrait,0,"single")==key(data,0,"single"),"unrelated rotation invalidated Single");
        require(key(portrait,0,"span")!=key(data,0,"span"),"uncalibrated panorama retained stale slice");
        auto moved=data; moved[1].y=180;
        require(key(moved,0,"span")!=key(data,0,"span"),"monitor movement ignored");
        auto replugged=data;std::reverse(replugged.begin(),replugged.end());
        require(key(replugged,1,"single")==key(data,0,"single"),"connector identity depends on index");
        replugged.pop_back();
        require(key(replugged,0,"single")==key(data,1,"single"),"unrelated unplug invalidated Single");
        require(key(replugged,0,"span")!=key(data,1,"span"),"missing display ignored");
        require(!cacheConnector("../DP-1") && !cacheConnector("A/B") && cacheConnector("DP-1"),"unsafe cache path");
        require(key(data,0,"single")!=sessionKey(data,0,"fixture",{{"mode","single"}},
            {{"fixture",{{"position",{{"zoom",1.25}}}}}}),"placement ignored");
    }
    for(RenderSize size:std::vector<RenderSize>{{1600,1200},{1920,1080},{1080,1920},{3440,1440}}){
        auto menu=ResolutionMenu({"demo",size},json::object(),true);
        require(menu.ratios[menu.ratioIndex]==size.ratio(),"monitor format selection");
        require(menu.ids.at(0)==""&&menu.ids.at(1)=="auto"&&menu.ids.at(2)=="original","special choices");
        int pixels=INT_MAX;
        for(size_t n=3;n<menu.ids.size();n++){
            auto sizes=renderSizes(size);
            auto it=std::find_if(sizes.begin(),sizes.end(),[&](auto s){return s.id()==menu.ids[n];});
            require(it!=sizes.end()&&it->ratio()==size.ratio()&&it->width*it->height<=pixels,"filtered descending choices");
            pixels=it->width*it->height;
        }
    }
    RenderOutput panel{"demo",{1920,1080}};
    json saved;
    setResolution(saved,panel,"800x600","");
    ResolutionMenu oldMenu(panel,saved,true);
    require(oldMenu.ratios[oldMenu.ratioIndex]=="4:3"&&oldMenu.ids[oldMenu.selected]=="800x600","saved format");
    setResolution(saved,panel,"","4:3");
    ResolutionMenu inherited(panel,saved,true);
    require(inherited.ratios[inherited.ratioIndex]=="4:3"&&inherited.selected==0,"format with inherited limit");
    json renderPrefs={{"mode","single"},{"screen",0},{"lightweight",true}};
    auto target=renderOutput(data,renderPrefs);
    require(target.key=="left" && renderLimit(target,renderPrefs,{})=="1920x1080","monitor auto size");
    renderPrefs["render_limits"]["left"]="1280x720";
    require(renderLimit(target,renderPrefs,{})=="1280x720","screen default");
    json profile;profile["render_limits"]["left"]="800x600";
    require(renderLimit(target,renderPrefs,profile)=="800x600","project override");
    renderPrefs["screen"]=1;
    require(renderLimit(renderOutput(data,renderPrefs),renderPrefs,profile)=="2560x1440","independent second screen");
    require(renderOutput(data,{{"mode","mirror"}}).size.id()=="2560x1440","mirror resolution");
    require(renderOutput(data,{{"mode","span"}}).size.id()=="4480x1440","panorama resolution");
    namespace quality=WallpaperEngine::Render::Quality;
    require(quality::parseLimit("1600x1200").valid(),"valid size rejected");
    for(auto invalid:{"-1x100","120x0","2x","65536x1080","1920x1080x2","foo"})
        require(!quality::parseLimit(invalid).valid(),"invalid render resolution accepted");
    auto physical=automaticCanvas(data,"physical");
    require(physical.rects[1].x==530&&physical.rects[0].y==physical.rects[1].y,"physical top alignment or adjacency failed");
    auto payload=renderLayout(physical,data);
    require(payload["left"][3]==1309&&payload["right"][3]==1440,"different pixel density was not compensated");
    require(payload["left"][2]==payload["right"][0],"rounding introduced a seam gap");
    // The same sampled panorama line must occupy the same physical height.
    double leftMM=360.0/payload["left"][3].get<int>()*300,rightMM=360.0/payload["right"][3].get<int>()*330;
    require(std::abs(leftMM-rightMM)<0.02,"physical seam continuity failed");
    auto pixels=automaticCanvas(data,"pixels");auto p=renderLayout(pixels,data);
    require(p["left"]==json::array({0,0,1920,1080})&&p["right"]==json::array({1920,0,2560,1440}),"logical pixel fallback changed");
    alignDisplays(physical,2);require(physical.rects[0].y==30&&physical.rects[1].y==0,"bottom alignment failed");
    alignDisplays(physical,1);require(physical.rects[0].y==15,"center alignment failed");
    alignDisplays(physical,0);moveDisplay(physical,1,534,3,8);require(physical.rects[1].x==530&&physical.rects[1].y==0,"edge snapping failed");
    moveDisplay(physical,1,600,-100,0);require(physical.rects[1].y==-100,"negative offset was not retained");
    auto settings=json{{"display_layout",canvasSettings(physical)}};
    auto restored=displayCanvas(data,settings);require(restored.rects[1].x==600&&restored.rects[1].y==-100,"named positions did not round trip");
    auto negative=renderLayout(restored,data);require(negative["right"][1]==0&&negative["left"][1].get<int>()>0,"normalization of negative positions failed");
    std::reverse(data.begin(),data.end());auto reordered=displayCanvas(data,settings);
    require(reordered.rects[0].name=="right"&&reordered.rects[0].x==600,"profile followed indices instead of connectors");
    moveDisplay(restored,1,100,0,0);require(!canvasError(restored).empty(),"overlapping displays accepted");
    rejects([&]{renderLayout(restored,data);},"overlap reached renderer");
    source[0]["scale"]=2;source[0]["transform"]=1;auto rotated=parseDisplays(source);
    require(rotated[1].width==1440&&rotated[1].height==2560&&rotated[1].mmHeight==600&&rotated[1].logicalWidth==720,"rotation or fractional scaling mishandled");
    source[0]["physicalWidth"]=0;auto estimated=parseDisplays(source);require(!estimated[1].measured&&estimated[1].mmWidth>0,"missing EDID dimensions not isolated");
    using namespace WallpaperEngine::Render::Helpers;
    auto decoded=SpanGeometry::parse(payload.dump());require(decoded.at("left").w==1309,"renderer snapshot parser mismatch");
    rejects([]{SpanGeometry::parse("{\"x\":[0,0,0,1080]}");},"zero rectangle accepted");
    rejects([]{SpanGeometry::parse("{\"x\":[0,0,1.2,1080]}");},"fractional render rectangle accepted");
    rejects([]{SpanGeometry::parse("{\"x\":[16000,0,1920,1080]}");},"oversized canvas accepted");
    rejects([]{SpanGeometry::parse("{}");},"empty explicit calibration accepted");
    std::cout<<"Physical display layout, snapping, alignments, persistence and renderer bridge passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
