#pragma once
#include "displays.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

namespace lab {
struct RenderSize {
    int width, height;
    bool operator==(const RenderSize&) const = default;
    std::string id() const { return std::to_string(width)+"x"+std::to_string(height); }
    std::string ratio() const {
        if(width<=0 || height<=0)return {};
        if(width<height){
            auto landscape=RenderSize{height,width}.ratio();
            auto split=landscape.find(':');
            return landscape.substr(split+1)+":"+landscape.substr(0,split);
        }
        // Common marketing ratios include several slightly different pixel grids.
        if(width==1366 && height==768)return "16:9";
        if((width==2560 && height==1080) || (width==3440 && height==1440) ||
           (width==3840 && height==1600) || (width==5120 && height==2160))return "21:9";
        if(width*10==height*16)return "16:10";
        int divisor=std::gcd(width,height);
        return std::to_string(width/divisor)+":"+std::to_string(height/divisor);
    }
    std::string label() const { return std::to_string(width)+" × "+std::to_string(height)+" · "+ratio(); }
};

struct RenderOutput {
    std::string key;
    RenderSize size;
    bool operator==(const RenderOutput&) const = default;
};

inline RenderOutput renderOutput(const std::vector<Display>& displays,const json& prefs) {
    if(displays.empty())return {"",{0,0}};
    auto mode=prefs.value("mode",std::string("span"));
    if(mode=="single" || displays.size()==1){
        const auto& d=displays[std::clamp(prefs.value("screen",0),0,int(displays.size())-1)];
        return {d.name,{d.width,d.height}};
    }
    RenderSize size{};
    double left=displays.front().x,top=displays.front().y,right=left,bottom=top,scale=1;
    for(const auto& d:displays){
        size.width=std::max(size.width,d.width);
        size.height=std::max(size.height,d.height);
        left=std::min(left,d.x);top=std::min(top,d.y);
        right=std::max(right,d.x+d.logicalWidth);
        bottom=std::max(bottom,d.y+d.logicalHeight);
        if(d.logicalWidth>0)scale=std::max(scale,d.width/d.logicalWidth);
    }
    if(mode=="span"){
        size.width=std::max(size.width,int(std::round((right-left)*scale)));
        size.height=std::max(size.height,int(std::round((bottom-top)*scale)));
    }
    return {mode=="span"?"@span":"@mirror",size};
}

inline std::vector<RenderSize> renderSizes(RenderSize screen) {
    std::vector<RenderSize> sizes={
        {3840,2160},{2560,1440},{1920,1080},{1600,900},{1366,768},{1280,720},{960,540},{640,360},
        {2560,1600},{1920,1200},{1680,1050},{1440,900},{1280,800},{960,600},
        {2048,1536},{1600,1200},{1280,960},{1024,768},{800,600},{640,480},
        {1280,1024},{1920,1280},{1440,960},{1080,720},{1080,1080},
        {5120,2160},{3440,1440},{2560,1080},{5120,1440},{3840,1080},{2560,720}
    };
    if(screen.height>screen.width)for(auto& s:sizes)std::swap(s.width,s.height);
    const auto ratio=screen.ratio();
    auto rank=[&](RenderSize s){
        if(s.ratio()!=ratio)return 2;
        return s.width<=screen.width && s.height<=screen.height?0:1;
    };
    std::stable_sort(sizes.begin(),sizes.end(),[&](auto a,auto b){return rank(a)<rank(b);});
    return sizes;
}

// Each independent connector and each shared layout has a separate preference.
inline std::string savedLimit(const json& doc,const std::string& output){
    auto limits=doc.find("render_limits");
    if(limits==doc.end() || !limits->is_object())return {};
    auto value=limits->find(output);
    return value!=limits->end() && value->is_string()?value->get<std::string>():std::string();
}
inline std::string renderLimit(const RenderOutput& output,const json& prefs,const json& profile){
    auto choice=savedLimit(profile,output.key);
    if(choice.empty())choice=savedLimit(prefs,output.key);
    if(choice.empty())choice=prefs.value("lightweight",false)?"auto":"original";
    if(choice=="auto")return output.size.width && output.size.height?output.size.id():"";
    if(choice=="original")return prefs.value("lightweight",false)?"original":"";
    for(auto size:renderSizes(output.size))if(size.id()==choice)return choice;
    return {};
}
}
