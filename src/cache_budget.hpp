#pragma once
#include <algorithm>
#include <filesystem>
#include <vector>

namespace lab {
// Only reproducible previews in a dedicated directory are eligible. Keep
// files needed by the current page even if that page alone exceeds budget.
template<class Eligible>
void trimPreviewCache(const std::filesystem::path& dir, uintmax_t budget, Eligible eligible) {
    namespace fs = std::filesystem;
    struct Entry {fs::path path; fs::file_time_type time; uintmax_t size;};
    std::vector<Entry> candidates;
    uintmax_t total=0;
    try {
        for(const auto& file:fs::directory_iterator(dir)){
            if(!fs::is_regular_file(file.symlink_status())) continue;
            auto size=file.file_size();
            total+=size;
            if(eligible(file.path())) candidates.push_back({file.path(),file.last_write_time(),size});
        }
        if(total<=budget)return;
        std::sort(candidates.begin(),candidates.end(),[](auto& a,auto& b){return a.time<b.time;});
        for(auto& entry:candidates){
            if(total<=budget)break;
            std::error_code error;
            if(fs::remove(entry.path,error))total-=entry.size;
        }
    } catch(const fs::filesystem_error&) {} // Cache maintenance is optional.
}
}
