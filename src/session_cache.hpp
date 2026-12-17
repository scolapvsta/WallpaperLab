#pragma once
#include "render_resolution.hpp"
#include <cctype>

namespace lab {
inline fs::path startupDirectory(){return stateDir()/"startup-frames";}

// Connector names are looked up verbatim on Wayland. Never interpret a name as
// a path, nor merge two names that sanitize to the same filename.
inline bool cacheConnector(const std::string& name){
    return !name.empty() && name.size()<=128 && std::all_of(name.begin(),name.end(),
        [](unsigned char c){return std::isalnum(c)||c=='-'||c=='_';});
}
inline fs::path startupPath(const std::string& output){
    return startupDirectory()/(output+".bin");
}
inline void clearSessionFrames(){
    std::error_code ec;
    fs::remove(stateDir()/"startup-frame.bin",ec);
    auto dir=startupDirectory();
    if(!fs::is_directory(fs::symlink_status(dir,ec)))return;
    for(fs::directory_iterator it(dir,ec),end;!ec&&it!=end;it.increment(ec)){
        auto path=it->path();
        if(path.extension()==".bin"&&cacheConnector(path.stem().string()))fs::remove(path,ec);
    }
    fs::remove(dir,ec);
}

// Store the complete comparison key inside the private file. A span slice
// depends on every display and the calibrated canvas. Single assignments
// survive unrelated hotplug events and changes in enumeration order.
inline std::string sessionKey(const std::vector<Display>& displays,int index,
                              const std::string& path,const json& prefs,const json& profiles){
    const auto& d=displays.at(index);
    const auto mode=prefs.value("mode",std::string("span"));
    auto geometry=[](const Display& screen){
        return json::array({screen.model,screen.width,screen.height,screen.logicalWidth,
                            screen.logicalHeight,screen.transform,screen.mmWidth,screen.mmHeight});
    };
    json profile=profiles.value(path,json::object());
    json key={{"project",path},{"connector",d.name},{"display",geometry(d)},{"mode",mode},
              {"profile",profile},{"scale",prefs.value("render_scale",100)},
              {"lightweight",prefs.value("lightweight",false)}};
    auto selection=prefs;
    selection["screen"]=index;
    key["limit"]=renderLimit(renderOutput(displays,selection),selection,profile);
    for(auto option:{"disable_particles","disable_parallax","disable_mouse"})
        key[option]=prefs.value(option,false);
    if(mode=="span"){
        for(const auto& screen:displays)
            key["layout"][screen.name]=json::array({screen.x,screen.y,geometry(screen)});
        if(prefs.contains("display_layout"))key["canvas"]=prefs.at("display_layout");
    }
    std::error_code ec;
    auto modified=fs::last_write_time(fs::path(path)/"project.json",ec);
    if(!ec)key["modified"]=modified.time_since_epoch().count();
    return key.dump();
}
}
