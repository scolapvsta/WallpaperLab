#pragma once
#include <filesystem>
#include <string>
struct wl_display;

namespace lab {
// One small, wallpaper-only sample. Never capture the desktop or greeter.
void cacheSessionFrame(const std::filesystem::path& file,const std::string& project,
                       unsigned width,unsigned height,const char* rgb);
class SessionFrame {
    wl_display* connection=nullptr;
public:
    SessionFrame()=default;
    SessionFrame(const SessionFrame&)=delete;
    SessionFrame& operator=(const SessionFrame&)=delete;
    ~SessionFrame();
    bool show(const std::filesystem::path& file,const std::string& project);
    void close();
};
}
