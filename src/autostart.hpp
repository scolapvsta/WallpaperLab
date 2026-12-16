#pragma once
#include "preferences.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

namespace lab {
inline fs::path startupFile() {
    return configDir().parent_path()/"autostart/wallpaper-lab.desktop";
}

inline std::string startupEntry() {
    const char* home = getenv("HOME");
    if (!home || !fs::path(home).is_absolute()) throw std::runtime_error("Invalid home directory");
    const auto launcher = (fs::path(home)/".local/bin/wallpaper-lab").string();
    // Desktop Entry Exec escaping is separate from shell escaping. There is
    // no shell here and no project path, preference or token in the entry.
    std::string quoted, plain;
    for (unsigned char c : launcher) {
        if (c < 32) throw std::runtime_error("Unsupported launcher path");
        if (c == '\\') plain += '\\';
        plain += c;
        if (c == '%') quoted += '%';
        if (c == '"' || c == '$' || c == '`' || c == '\\') quoted += "\\\\";
        if (c == '\\') quoted += '\\';
        quoted += c;
    }
    return "[Desktop Entry]\nType=Application\nName=Wallpaper Lab\n"
           "Comment=Restore saved wallpapers without opening the library\n"
           "Terminal=false\nStartupNotify=false\n"
           "TryExec=" + plain + "\nX-Wallpaper-Lab-Managed=true\nExec=\"" + quoted + "\" --session-start\n";
}

// Plain Hyprland starts its own target but may leave XDG autostart inactive.
// Request just our generated unit. UWSM and XDG can request the very same unit.
inline fs::path startupHook(){
    return configDir().parent_path()/"systemd/user/hyprland-session.target.d/50-wallpaper-lab.conf";
}
inline std::string startupHookEntry(){
    return "[Unit]\n# Managed by Wallpaper Lab\nWants=app-wallpaper\\x2dlab@autostart.service\n";
}
inline bool managedStartupFile(const fs::path& file,const std::string& expected){
    if(!fs::is_regular_file(fs::symlink_status(file))||fs::file_size(file)!=expected.size())return false;
    std::ifstream input(file);
    return std::string(std::istreambuf_iterator<char>(input), {})==expected;
}
inline bool startupEnabled(){
    try{return managedStartupFile(startupFile(),startupEntry());}
    catch(const std::exception&){return false;}
}
inline void publishStartupFile(const fs::path& file,const std::string& content){
    fs::create_directories(file.parent_path());
    auto temp = file.string() + ".XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd < 0) throw std::runtime_error("Cannot create autostart entry");
    const auto bytes = write(fd, content.data(), content.size());
    const bool complete = close(fd) == 0 && bytes == static_cast<ssize_t>(content.size());
    // Link without replacement to avoid overwriting a concurrent user edit.
    const bool published = complete && link(temp.c_str(), file.c_str()) == 0;
    unlink(temp.c_str());
    if (!published) throw std::runtime_error("Cannot publish autostart entry");
}

inline void setStartup(bool enable,bool repair=false){
    ControllerLock lock;
    auto file=startupFile(),hook=startupHook();
    const bool present=fs::exists(fs::symlink_status(file)),linked=fs::exists(fs::symlink_status(hook));
    if(repair&&!startupEnabled())return;
    if((present&&!startupEnabled())||(linked&&!managedStartupFile(hook,startupHookEntry())))
        throw std::runtime_error("An unrelated or edited autostart entry already exists");
    if(enable==present&&enable==linked)return;
    if(enable){
        auto launcher=fs::path(getenv("HOME"))/".local/bin/wallpaper-lab";
        if(!fs::is_regular_file(launcher)||access(launcher.c_str(),X_OK))
            throw std::runtime_error("Install the Wallpaper Lab launcher before enabling autostart");
    }
    if(present||linked){
        auto backup=stateDir()/"backups"/("autostart-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
        fs::create_directories(backup);
        if(present)fs::copy_file(file,backup/file.filename());
        if(linked)fs::copy_file(hook,backup/hook.filename());
    }
    if(enable){
        if(!present)publishStartupFile(file,startupEntry());
        try{if(!linked)publishStartupFile(hook,startupHookEntry());}
        catch(...){if(!present)fs::remove(file);throw;}
    }else{
        if(linked)fs::remove(hook);
        if(present)fs::remove(file);
        std::error_code ec;fs::remove(stateDir()/"startup-frame.bin",ec);
    }
}
}
