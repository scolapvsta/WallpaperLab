#include "session_frame.hpp"
#include <algorithm>
#include <turbojpeg.h>
#include <memory>
#include <map>
#include <wayland-client.h>
// The scanner emits a parameter named after a C++ keyword.
#define namespace layer_namespace
#include "wlr-layer-shell-unstable-v1-protocol.h"
#undef namespace
#include "viewporter.h"
#include <sys/mman.h>
#include <unistd.h>
#include <cstdint>
#include <fstream>
#include <vector>
#include <cmath>

namespace lab {
namespace {
// Older files had no connector or geometry identity. Never reuse them.
struct Header { uint32_t version,width,height,length,bytes; };
constexpr size_t maxBytes=4*1024*1024;
bool valid(const Header& h){
    return h.version==3 && h.width && h.height && h.width<=2560 && h.height<=2560 &&
           h.width*h.height<=2560*1440 && h.length>0 && h.length<=65536;
}
using Codec=std::unique_ptr<void,decltype(&tj3Destroy)>;
struct Output { wl_output* handle=nullptr; std::string name; };
struct Globals {
    std::map<uint32_t,Output> outputs;
    wl_compositor* compositor=nullptr;
    wl_shm* shm=nullptr;
    zwlr_layer_shell_v1* layers=nullptr;
    wp_viewporter* viewporter=nullptr;
};
void bind(void* ptr,wl_registry* registry,uint32_t name,const char* interface,uint32_t version){
    auto& g=*static_cast<Globals*>(ptr);
    // Null output means "choose any display". Never fall back to it.
    if(std::string_view(interface)==wl_output_interface.name && version>=4){
        static const wl_output_listener events={
            [](void*,wl_output*,int32_t,int32_t,int32_t,int32_t,int32_t,const char*,const char*,int32_t){},
            [](void*,wl_output*,uint32_t,int32_t,int32_t,int32_t){},
            [](void*,wl_output*){}, [](void*,wl_output*,int32_t){},
            [](void* data,wl_output*,const char* value){static_cast<Output*>(data)->name=value;},
            [](void*,wl_output*,const char*){}
        };
        auto& output=g.outputs[name];
        output.handle=static_cast<wl_output*>(wl_registry_bind(registry,name,&wl_output_interface,4));
        wl_output_add_listener(output.handle,&events,&output);
        return;
    }
    auto get=[&](auto*& dest,const wl_interface& type){
        if(!dest && std::string_view(interface)==type.name)
            dest=static_cast<std::remove_reference_t<decltype(dest)>>(wl_registry_bind(registry,name,&type,1));
    };
    get(g.compositor,wl_compositor_interface);get(g.shm,wl_shm_interface);
    get(g.layers,zwlr_layer_shell_v1_interface);get(g.viewporter,wp_viewporter_interface);
}
struct Size {uint32_t width=0,height=0;};
void configure(void* ptr,zwlr_layer_surface_v1* surface,uint32_t serial,uint32_t width,uint32_t height){
    zwlr_layer_surface_v1_ack_configure(surface,serial);
    *static_cast<Size*>(ptr)={width,height};
}
}
void cacheSessionFrame(const std::filesystem::path& file,const std::string& key,
                       unsigned width,unsigned height,const char* rgb){
    Header header{3,width,height,uint32_t(key.size()),0};
    if(!valid(header)||!rgb)return;
    Codec encoder(tj3Init(TJINIT_COMPRESS),tj3Destroy);
    if(!encoder||tj3Set(encoder.get(),TJPARAM_QUALITY,94)||
       tj3Set(encoder.get(),TJPARAM_SUBSAMP,TJSAMP_444))return;
    unsigned char* compressed=nullptr;
    size_t bytes=0;
    int error=tj3Compress8(encoder.get(),reinterpret_cast<const unsigned char*>(rgb),
                           width,0,height,TJPF_RGB,&compressed,&bytes);
    std::unique_ptr<unsigned char,decltype(&tj3Free)> jpeg(compressed,tj3Free);
    if(error||!bytes||bytes>maxBytes)return;
    header.bytes=uint32_t(bytes);
    std::string tmp=file.string()+".XXXXXX";
    int fd=mkstemp(tmp.data());
    if(fd<0)return;
    bool ok=write(fd,&header,sizeof(header))==sizeof(header)&&
            write(fd,key.data(),header.length)==header.length&&
            write(fd,jpeg.get(),bytes)==ssize_t(bytes);
    if(::close(fd)!=0||!ok||rename(tmp.c_str(),file.c_str())!=0)unlink(tmp.c_str());
}
SessionFrame::~SessionFrame(){close();}
void SessionFrame::close(){
    if(connection)wl_display_disconnect(connection);
    connection=nullptr;
}
bool SessionFrame::show(const std::filesystem::path& file,const std::string& key,const Display& display){
    std::ifstream input(file,std::ios::binary);
    Header header{};
    if(!input.read(reinterpret_cast<char*>(&header),sizeof(header))||!valid(header)||header.length!=key.size())return false;
    std::string saved(header.length,'\0');
    if(!input.read(saved.data(),saved.size())||saved!=key)return false;
    const double scale=std::min({1.,2560./std::max(display.width,display.height),
                                 1440./std::min(display.width,display.height)});
    if(header.width+2<display.width*scale || header.height+2<display.height*scale)return false;
    const auto count=header.width*header.height;
    if(!header.bytes||header.bytes>maxBytes)return false;
    std::vector<unsigned char> jpeg(header.bytes);
    if(!input.read(reinterpret_cast<char*>(jpeg.data()),jpeg.size()) || input.peek()!=EOF)return false;
    Codec decoder(tj3Init(TJINIT_DECOMPRESS),tj3Destroy);
    if(!decoder||tj3Set(decoder.get(),TJPARAM_STOPONWARNING,1)||
       tj3DecompressHeader(decoder.get(),jpeg.data(),jpeg.size())||
       tj3Get(decoder.get(),TJPARAM_JPEGWIDTH)!=int(header.width)||
       tj3Get(decoder.get(),TJPARAM_JPEGHEIGHT)!=int(header.height))return false;

    // This short, private Wayland connection owns the temporary surface. The
    // renderer uses a separate connection and starts without waiting for a GPU.
    connection=wl_display_connect(nullptr);
    if(!connection)return false;
    Globals globals;
    auto registry=wl_display_get_registry(connection);
    static const wl_registry_listener listener={bind,[](void* data,wl_registry*,uint32_t id){
        auto& outputs=static_cast<Globals*>(data)->outputs;
        if(auto it=outputs.find(id);it!=outputs.end())it->second.handle=nullptr;
    }};
    wl_registry_add_listener(registry,&listener,&globals);
    if(wl_display_roundtrip(connection)<0||!globals.shm||!globals.layers||!globals.compositor||!globals.viewporter)return false;
    if(wl_display_roundtrip(connection)<0)return false;
    auto target=std::find_if(globals.outputs.begin(),globals.outputs.end(),
        [&](const auto& pair){return pair.second.handle && pair.second.name==display.name;});
    if(target==globals.outputs.end())return false;
    auto surface=wl_compositor_create_surface(globals.compositor);
    auto region=wl_compositor_create_region(globals.compositor);
    wl_surface_set_input_region(surface,region);
    auto layer=zwlr_layer_shell_v1_get_layer_surface(globals.layers,surface,target->second.handle,
        ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND,"wallpaper-lab-background");
    Size size;
    static const zwlr_layer_surface_v1_listener events={configure,[](void* data,zwlr_layer_surface_v1*){*static_cast<Size*>(data)={};}};
    zwlr_layer_surface_v1_add_listener(layer,&events,&size);
    zwlr_layer_surface_v1_set_anchor(layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM|
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT|ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(layer,-1);
    wl_surface_commit(surface);
    if(wl_display_roundtrip(connection)<0||!target->second.handle||!size.width||!size.height||
       std::abs(size.width-display.logicalWidth)>2 || std::abs(size.height-display.logicalHeight)>2 ||
       std::abs(double(size.width)*header.height/(double(size.height)*header.width)-1)>.01)return false;
    int fd=memfd_create("wallpaper-startup",MFD_CLOEXEC);
    if(fd<0)return false;
    auto bytes=count*4;
    if(ftruncate(fd,bytes)){::close(fd);return false;}
    auto data=static_cast<uint32_t*>(mmap(nullptr,bytes,PROT_WRITE,MAP_SHARED,fd,0));
    if(data==MAP_FAILED){::close(fd);return false;}
    // Decode directly into the Wayland buffer, with no second RGB canvas.
    int error=tj3Decompress8(decoder.get(),jpeg.data(),jpeg.size(),
                             reinterpret_cast<unsigned char*>(data),0,TJPF_BGRA);
    munmap(data,bytes);
    if(error){::close(fd);return false;}
    auto pool=wl_shm_create_pool(globals.shm,fd,bytes);
    ::close(fd);
    auto buffer=wl_shm_pool_create_buffer(pool,0,header.width,header.height,header.width*4,WL_SHM_FORMAT_XRGB8888);
    auto viewport=wp_viewporter_get_viewport(globals.viewporter,surface);
    wp_viewport_set_destination(viewport,size.width,size.height);
    wl_surface_attach(surface,buffer,0,0);
    wl_surface_damage(surface,0,0,size.width,size.height);
    wl_surface_commit(surface);
    return wl_display_flush(connection)>=0;
}
}
