#pragma once
#include "catalog.hpp"
#include <cstdlib>
#include <fstream>
#include <unistd.h>

namespace lab {
// Only the published build may adopt a renderer started by the immediately
// preceding installation. Staging --restore must leave the previous one alive.
inline bool previousRenderer(const fs::path& self,const fs::path& other) {
    if(other.filename()!="wallpaper-lab")return false;
    const char* data=getenv("XDG_DATA_HOME");
    const char* home=getenv("HOME");
    if(!home||!*home)return false;
    auto legacy=fs::path(home)/".local/share/wallpaper-lab/runtime";
    auto base=fs::weakly_canonical(data&&*data?fs::path(data):legacy.parent_path().parent_path())/"wallpaper-lab";
    auto releases=base/"releases";
    if(self.parent_path().parent_path()!=releases || fs::is_symlink(releases))return false;
    if(other.parent_path()!=legacy && other.parent_path().parent_path()!=releases)return false;
    auto receipt=base/"installation.json";
    if(!fs::is_regular_file(fs::symlink_status(receipt)))return false;
    auto state=readJson(receipt);
    return state.at("runtime")==self.parent_path().string()
        && state.value("previous_runtime",std::string())==other.parent_path().string();
}

inline bool rendererRole(pid_t pid,const json& process) {
    if(getpgid(pid)!=pid)return false;
    std::ifstream command("/proc/"+std::to_string(pid)+"/cmdline",std::ios::binary);
    std::string argument;
    if(!std::getline(command,argument,'\0')||!std::getline(command,argument,'\0'))return false;
    if(!process.contains("path"))
        return argument=="--render" || argument=="--awww-render" ||
               argument=="--login-preview" || argument=="--switcher-preview";
    return argument==(process.value("backend",std::string())=="awww"?"--awww-render":"--render");
}
}
