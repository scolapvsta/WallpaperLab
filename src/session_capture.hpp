#pragma once
#include "cache_budget.hpp"
#include "session_cache.hpp"
#include "session_frame.hpp"
#include <chrono>
#include <fstream>
#include <map>
#include <thread>
#include <unistd.h>

namespace lab {
struct FrameSource {
    json process;
    std::string key;
    int width,height;
};

// The caller holds the controller lock. A single batch uses one deadline even
// when a renderer is paused, disconnected or slow to produce its first frame.
template<class IsOwned>
void captureSessionFrames(const fs::path& feed,std::map<std::string,FrameSource> sources,
                          IsOwned isOwned,int transitionMs=0){
    if(sources.empty())return;
    using namespace std::chrono;
    auto batch=std::to_string(getpid())+"-"+std::to_string(steady_clock::now().time_since_epoch().count());
    auto directory=feed/("startup-"+batch);
    auto request=feed/"transition-request.json";
    fs::create_directories(startupDirectory());
    fs::create_directories(directory);
    struct Cleanup {
        fs::path file,folder;
        ~Cleanup(){
            std::error_code ec;
            fs::remove(file,ec);
            fs::remove_all(folder,ec);
        }
    } cleanup{request,directory};
    std::error_code ec;
    fs::remove(stateDir()/"startup-frame.bin",ec);
    json targets=json::object();
    for(const auto& [name,source]:sources)
        targets[std::to_string(source.process.at("pid").get<int>())][name]=source.process.at("path");
    // A long transition can exceed the feed's two-second request lifetime.
    // Wait only for its excess. The renderer excludes intermediate blends.
    if(transitionMs>1000)std::this_thread::sleep_for(milliseconds(transitionMs-1000));
    writeJson(request,{{"batch",batch},{"startup_outputs",targets}});
    auto deadline=steady_clock::now()+milliseconds(850+std::min(1000,transitionMs));
    while(!sources.empty() && steady_clock::now()<deadline){
        std::this_thread::sleep_for(milliseconds(16));
        for(auto it=sources.begin();it!=sources.end();){
            const auto& [name,source]=*it;
            auto sample=directory/(name+".bin");
            if(!fs::is_regular_file(sample,ec)){++it;continue;}
            std::ifstream input(sample,std::ios::binary);
            uint32_t header[5]{};
            if(input.read(reinterpret_cast<char*>(header),sizeof(header)) &&
               header[0]==0x574c4631 && header[1]==source.process.at("pid").get<uint32_t>() &&
               isOwned(source.process)){
                unsigned w=header[2],h=header[3];
                if(w && h && w<=2560 && h<=2560 && w*h<=2560*1440 &&
                   std::abs(double(w)*source.height/(double(h)*source.width)-1)<.01){
                    std::vector<char> pixels(size_t(w)*h*3);
                    if(input.read(pixels.data(),pixels.size()))
                        cacheSessionFrame(startupPath(name),source.key,w,h,pixels.data());
                }
            }
            fs::remove(sample,ec);
            it=sources.erase(it);
        }
    }
    trimPreviewCache(startupDirectory(),32*1024*1024,[](const fs::path& p){
        return p.extension()==".bin" && cacheConnector(p.stem().string());
    });
}
}
