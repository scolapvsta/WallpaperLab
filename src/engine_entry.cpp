// Renderer entry point derived from Almamu/linux-wallpaperengine src/main.cpp (GPL-3.0).
// Wallpaper Lab embeds the engine library and reports readiness after rendering.
#include <GL/glew.h>
#include "render_gpu.hpp"
#include "WallpaperEngine/Render/Helpers/RenderQuality.h"
#include "WallpaperEngine/Application/ApplicationContext.h"
#include "WallpaperEngine/Application/WallpaperApplication.h"
#include "WallpaperEngine/Logging/Log.h"
#include <csignal>
#include "desktop_surface.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <unistd.h>
#include <sys/prctl.h>
#include "login_runtime.hpp"
#include "audio_policy.hpp"
#include "WallpaperEngine/Render/Helpers/ProfileStamp.h"
#include <chrono>
#include "WallpaperEngine/Render/Helpers/SpanGeometry.h"
#include "WallpaperEngine/Render/Helpers/WallpaperPlacement.h"
static bool ownerAlive(const nlohmann::json& owner){
    if(owner.empty())return true;
    try{int pid=owner.at("pid");std::filesystem::path proc="/proc/"+std::to_string(pid);std::ifstream f(proc/"stat");std::string stat,field;std::getline(f,stat);std::istringstream fields(stat.substr(stat.rfind(')')+2));for(int i=0;i<=19;i++)fields>>field;return pid>1&&field==owner.at("start").get<std::string>()&&std::filesystem::read_symlink(proc/"exe").string()==owner.at("exe").get<std::string>();}catch(...){return false;}
}
static volatile sig_atomic_t stopRequested=0;
static void stopHandler(int) {stopRequested=1;}
int engineMain(int argc,char**argv,const std::string& ready) {
    try {
        sLog.addOutput(new std::ostream(std::cout.rdbuf()));
        sLog.addError(new std::ostream(std::cerr.rdbuf()));
        // The layout is an immutable snapshot passed only to this renderer.
        nlohmann::json owner;std::vector<char*> engineArgs={argv[0]};std::string layout,position,profileFile,liveFile,project,feed;
        unsetenv("WALLPAPER_LAB_HIDDEN_RENDER");
        unsetenv("WALLPAPER_LAB_RENDER_SCALE");
        unsetenv("WALLPAPER_LAB_RESOLUTION");
        unsetenv("WALLPAPER_LAB_LIGHTWEIGHT");
        unsetenv("WALLPAPER_LAB_MEDIA_METADATA");
        unsetenv("WALLPAPER_LAB_WEB_NETWORK");
        std::string gpuId;
        for(int i=1;i<argc;i++){
            if(std::string(argv[i])=="--lab-owner"){if(++i>=argc)throw std::runtime_error("Missing renderer owner");owner=nlohmann::json::parse(argv[i]);if(!ownerAlive(owner))throw std::runtime_error("Renderer owner is no longer alive");
            }else if(std::string(argv[i])=="--lab-parent"){
                if(++i>=argc)throw std::runtime_error("Missing renderer owner");
                int parent=std::stoi(argv[i]);
                if(parent<=1||prctl(PR_SET_PDEATHSIG,SIGTERM)||getppid()!=parent)throw std::runtime_error("Renderer owner is no longer alive");
            }else if(std::string(argv[i])=="--lab-media-metadata"){setenv("WALLPAPER_LAB_MEDIA_METADATA","1",1);
            }else if(std::string(argv[i])=="--lab-web-network"){setenv("WALLPAPER_LAB_WEB_NETWORK","1",1);
            }else if(std::string(argv[i])=="--lab-hidden"){setenv("WALLPAPER_LAB_HIDDEN_RENDER","1",1);
            }else if(std::string(argv[i])=="--lab-lightweight"){
                setenv("WALLPAPER_LAB_LIGHTWEIGHT","1",1);
            }else if(std::string(argv[i])=="--lab-resolution"){
                if(++i>=argc || (std::string_view(argv[i])!="original" &&
                    !WallpaperEngine::Render::Quality::parseLimit(argv[i]).valid()))
                    throw std::runtime_error("Invalid render scale");
                setenv("WALLPAPER_LAB_RESOLUTION",argv[i],1);
            }else if(std::string(argv[i])=="--lab-scale"){
                if(++i>=argc || (std::string_view(argv[i])!="50" && std::string_view(argv[i])!="75"))
                    throw std::runtime_error("Invalid render scale");
                setenv("WALLPAPER_LAB_RENDER_SCALE",argv[i],1);
            }else if(std::string(argv[i])=="--lab-gpu"){if(++i>=argc)throw std::runtime_error("GPU mancante");gpuId=argv[i];
            }else if(std::string(argv[i])=="--lab-transition"){if(++i>=argc)throw std::runtime_error("Transizione mancante");setenv("WALLPAPER_LAB_TRANSITION",argv[i],1);
            }else if(std::string(argv[i])=="--lab-layout"){
                if(++i>=argc)throw std::runtime_error("Geometria del panorama mancante");
                layout=argv[i];WallpaperEngine::Render::Helpers::SpanGeometry::parse(layout);
            }else if(std::string(argv[i])=="--lab-position"){
                if(++i>=argc)throw std::runtime_error("Posizione dello sfondo mancante");
                position=argv[i];WallpaperEngine::Render::Helpers::WallpaperPlacement::parse(position);
            }else if(std::string(argv[i])=="--lab-profile-file"||std::string(argv[i])=="--lab-live-file"||std::string(argv[i])=="--lab-project"||std::string(argv[i])=="--lab-feed-dir"){
                std::string key=argv[i];if(++i>=argc)throw std::runtime_error("Parametro live mancante");
                if(key=="--lab-profile-file")profileFile=argv[i];else if(key=="--lab-live-file")liveFile=argv[i];else if(key=="--lab-project")project=argv[i];else feed=argv[i];
            }else engineArgs.push_back(argv[i]);
        }
        if(layout.empty())unsetenv("WALLPAPER_LAB_SPAN_LAYOUT");else setenv("WALLPAPER_LAB_SPAN_LAYOUT",layout.c_str(),1);
        if(position.empty())unsetenv("WALLPAPER_LAB_POSITION");else setenv("WALLPAPER_LAB_POSITION",position.c_str(),1);
        for(auto [name,value]:std::vector<std::pair<const char*,std::string>>{{"WALLPAPER_LAB_PROFILE_FILE",profileFile},{"WALLPAPER_LAB_LIVE_FILE",liveFile},{"WALLPAPER_LAB_PROJECT",project},{"WALLPAPER_LAB_FEED_DIR",feed}}){if(value.empty())unsetenv(name);else setenv(name,value.c_str(),1);}
        // Recheck the driver at launch without loading the PCI name database.
        std::vector<lab::RenderGpu> devices;
        if(!gpuId.empty())devices=lab::renderGpus("/dev/dri/by-path","/sys/bus/pci/devices",{});
        auto gpu=lab::selectedGpu(gpuId,devices);
        if(gpu)lab::configureRenderGpu(*gpu);
        int engineCount=engineArgs.size();engineArgs.push_back(nullptr);
        WallpaperEngine::Application::ApplicationContext context(engineCount,engineArgs.data());
        context.loadSettingsFromArgv();
        WallpaperEngine::Application::WallpaperApplication app(context);
        if(context.settings.general.onlyListProperties) return 0;
        std::signal(SIGTERM,stopHandler);std::signal(SIGINT,stopHandler);
        if(context.settings.render.mode==WallpaperEngine::Application::ApplicationContext::DESKTOP_BACKGROUND)lab::prepareDesktopSurface();
        app.setup();
        const auto* vendor=reinterpret_cast<const char*>(glGetString(GL_VENDOR));
        const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        std::cerr<<"OpenGL renderer: "<<(renderer?renderer:"unknown")<<" ("<<(vendor?vendor:"unknown")<<")\n";
        // Exit before the readiness handshake so the previous wallpaper stays active.
        if(!lab::acceptsRenderer(gpu,vendor?vendor:"",renderer?renderer:"")){
            std::cerr<<"Cannot use selected GPU "<<gpu->id<<", refusing fallback renderer\n";
            app.cleanup();
            return 1;
        }
        int frames=0;bool reportedReady=false;auto lastAudio=std::chrono::steady_clock::time_point{};
        auto lastOwner=std::chrono::steady_clock::time_point{};
        WallpaperEngine::Render::Helpers::ProfileStamp audioStamp, profileStamp;
        auto audioSettings=std::filesystem::path(profileFile).parent_path()/"settings.json";
        while(context.state.general.keepRunning && !stopRequested && !wallpaper_lab_login_quit()) {
            auto now=std::chrono::steady_clock::now();
            if(now-lastOwner>=std::chrono::milliseconds(200)){lastOwner=now;if(!ownerAlive(owner))break;}
            if(!profileFile.empty()&&!project.empty()&&now-lastAudio>=std::chrono::milliseconds(100)){
                lastAudio=now;
                bool changed=audioStamp.changed(audioSettings.c_str(),nullptr);
                if(profileStamp.changed(profileFile.c_str(),nullptr)||changed){
                    if(auto enabled=lab::savedAudioEnabled(audioSettings,profileFile,project))
                        context.state.audio.volume=context.settings.audio.enabled&&*enabled?100:0;
                }
            }
            app.render();
            if(++frames>=3 && !reportedReady && app.isReady() && context.state.general.keepRunning && !stopRequested && !ready.empty()) { std::ofstream f(ready);f<<getpid()<<'\n';reportedReady=true; }
        }
        app.cleanup();
        return 0;
    } catch(const std::exception& e) { std::cerr<<"Renderer: "<<e.what()<<'\n'; return 1; }
}
