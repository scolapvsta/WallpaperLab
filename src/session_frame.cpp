#include "session_frame.hpp"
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
struct Header { uint32_t version,width,height,length; };
bool valid(const Header& h){
    return h.version==1 && h.width && h.height && h.width<=2048 && h.height<=2048 &&
           h.width*h.height<=640*640 && h.length>0 && h.length<=4096;
}
struct Globals {
    wl_compositor* compositor=nullptr;
    wl_shm* shm=nullptr;
    zwlr_layer_shell_v1* layers=nullptr;
    wp_viewporter* viewporter=nullptr;
};
void bind(void* ptr,wl_registry* registry,uint32_t name,const char* interface,uint32_t){
    auto& g=*static_cast<Globals*>(ptr);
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
void cacheSessionFrame(const std::filesystem::path& file,const std::string& project,
                       unsigned width,unsigned height,const char* rgb){
    Header header{1,width,height,uint32_t(project.size())};
    if(!valid(header))return;
    std::string tmp=file.string()+".XXXXXX";
    int fd=mkstemp(tmp.data());
    if(fd<0)return;
    const auto count=ssize_t(width*height*3);
    bool ok=write(fd,&header,sizeof(header))==sizeof(header)&&
            write(fd,project.data(),header.length)==header.length&&write(fd,rgb,count)==count;
    if(::close(fd)!=0||!ok||rename(tmp.c_str(),file.c_str())!=0)unlink(tmp.c_str());
}
SessionFrame::~SessionFrame(){close();}
void SessionFrame::close(){
    if(connection)wl_display_disconnect(connection);
    connection=nullptr;
}
bool SessionFrame::show(const std::filesystem::path& file,const std::string& project){
    std::ifstream input(file,std::ios::binary);
    Header header{};
    if(!input.read(reinterpret_cast<char*>(&header),sizeof(header))||!valid(header)||header.length!=project.size())return false;
    std::string saved(header.length,'\0');
    if(!input.read(saved.data(),saved.size())||saved!=project)return false;
    const auto count=header.width*header.height;
    std::vector<unsigned char> rgb(count*3);
    if(!input.read(reinterpret_cast<char*>(rgb.data()),rgb.size()))return false;

    // This short, private Wayland connection owns the temporary surface. The
    // renderer uses a separate connection and starts without waiting for a GPU.
    connection=wl_display_connect(nullptr);
    if(!connection)return false;
    Globals globals;
    auto registry=wl_display_get_registry(connection);
    static const wl_registry_listener listener={bind,[](void*,wl_registry*,uint32_t){}};
    wl_registry_add_listener(registry,&listener,&globals);
    if(wl_display_roundtrip(connection)<0||!globals.shm||!globals.layers||!globals.compositor||!globals.viewporter)return false;
    auto surface=wl_compositor_create_surface(globals.compositor);
    auto region=wl_compositor_create_region(globals.compositor);
    wl_surface_set_input_region(surface,region);
    auto layer=zwlr_layer_shell_v1_get_layer_surface(globals.layers,surface,nullptr,
        ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND,"wallpaper-lab-startup");
    Size size;
    static const zwlr_layer_surface_v1_listener events={configure,[](void* data,zwlr_layer_surface_v1*){*static_cast<Size*>(data)={};}};
    zwlr_layer_surface_v1_add_listener(layer,&events,&size);
    zwlr_layer_surface_v1_set_anchor(layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM|
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT|ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(layer,-1);
    wl_surface_commit(surface);
    if(wl_display_roundtrip(connection)<0||!size.width||!size.height||
       std::abs(double(size.width)*header.height/(double(size.height)*header.width)-1)>.01)return false;
    int fd=memfd_create("wallpaper-startup",MFD_CLOEXEC);
    if(fd<0)return false;
    auto bytes=count*4;
    if(ftruncate(fd,bytes)){::close(fd);return false;}
    auto data=static_cast<uint32_t*>(mmap(nullptr,bytes,PROT_WRITE,MAP_SHARED,fd,0));
    if(data==MAP_FAILED){::close(fd);return false;}
    for(unsigned i=0;i<count;++i)data[i]=0xff000000u|(rgb[3*i]<<16)|(rgb[3*i+1]<<8)|rgb[3*i+2];
    munmap(data,bytes);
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
