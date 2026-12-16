#pragma once
#include "catalog.hpp"
#include <future>
#include <map>
namespace lab {
using VideoSizes = std::map<std::string,std::pair<int,int>>;
using VideoScan = std::future<VideoSizes>;
// Return the sorted catalog immediately, then merge by project path on the
// UI thread. The worker never references live catalog objects or textures.
std::vector<Item> scanForSelector(const std::vector<fs::path>& roots,VideoScan& task);
void mergeVideoSizes(std::vector<Item>& items,const VideoSizes& sizes);
}
