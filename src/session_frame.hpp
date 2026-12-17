#pragma once
#include "displays.hpp"
#include <string>
struct wl_display;

namespace lab {
// One wallpaper-only sample per output. Never capture the desktop or greeter.
void cacheSessionFrame(const std::filesystem::path& file,const std::string& key,
                       unsigned width,unsigned height,const char* rgb);
class SessionFrame {
    wl_display* connection=nullptr;
public:
    SessionFrame()=default;
    SessionFrame(const SessionFrame&)=delete;
    SessionFrame& operator=(const SessionFrame&)=delete;
    ~SessionFrame();
    bool show(const std::filesystem::path& file,const std::string& key,const Display& display);
    void close();
};
}
