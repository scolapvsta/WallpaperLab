#include "render_gpu.hpp"
#include <fstream>
#include <iostream>
#include <unistd.h>
namespace fs=std::filesystem;
static void check(bool ok){if(!ok)throw std::runtime_error("Render GPU regression");}
int main(){
 auto root=fs::temp_directory_path()/("wallpaper-gpus-"+std::to_string(getpid()));
 try{
  fs::create_directories(root/"by-path");
  for(auto name:{"pci-0000:03:00.0-render","pci-0000:03:00.0-card","pci-0000:12:00.0-render","platform-simple-framebuffer.0-card"})std::ofstream(root/"by-path"/name);
  fs::create_directories(root/"pci/0000:03:00.0");std::ofstream(root/"pci/0000:03:00.0/vendor")<<"0x1002\n";std::ofstream(root/"pci/0000:03:00.0/device")<<"0x744c\n";
  fs::create_directories(root/"pci/0000:12:00.0");std::ofstream(root/"pci/0000:12:00.0/vendor")<<"0x1002\n";std::ofstream(root/"pci/0000:12:00.0/device")<<"0x164e\n";
  std::ofstream(root/"pci.ids")<<"# comment\n1002  Advanced Micro Devices, Inc. [AMD/ATI]\n\t744c  Navi 31 [Radeon RX 7900 XT/7900 XTX]\n\t\t1002 0e3b  subsystem\n";
  auto gpus=lab::renderGpus(root/"by-path",root/"pci",root/"pci.ids");
  check(gpus.size()==2);
  check(gpus[0].id=="pci-0000_03_00_0"&&gpus[0].label=="Radeon RX 7900 XT/7900 XTX (0000:03:00.0)");
  check(gpus[1].id=="pci-0000_12_00_0"&&gpus[1].label=="1002:164e (0000:12:00.0)");
  check(lab::selectedGpu("pci-0000_12_00_0",gpus)==&gpus[1]);
  check(!lab::selectedGpu("",gpus)&&!lab::selectedGpu("pci-0000_99_00_0",gpus));
  check(lab::renderGpus(root/"missing").empty());
  auto device=root/"pci/0000:12:00.0";
  std::ofstream(device/"vendor")<<"0x10de\n";
  fs::create_symlink("../../drivers/nouveau",device/"driver");
  auto mesa=lab::renderGpus(root/"by-path",root/"pci",{});
  check(!mesa[1].nvidiaOffload);
  fs::remove(device/"driver");
  fs::create_symlink("../../drivers/nvidia",device/"driver");
  auto hybrid=lab::renderGpus(root/"by-path",root/"pci",{});
  check(!hybrid[0].nvidiaOffload&&hybrid[1].nvidiaOffload);
  setenv("DRI_PRIME","1",1);
  setenv("__NV_PRIME_RENDER_OFFLOAD_PROVIDER","stale",1);
  lab::configureRenderGpu(hybrid[1]);
  auto env=[](const char* key){auto value=getenv(key);return std::string(value?value:"");};
  check(!getenv("DRI_PRIME")&&!getenv("__NV_PRIME_RENDER_OFFLOAD_PROVIDER"));
  check(env("__NV_PRIME_RENDER_OFFLOAD")=="1"&&env("__GLX_VENDOR_LIBRARY_NAME")=="nvidia");
  lab::configureRenderGpu(mesa[1]);
  check(env("DRI_PRIME")==mesa[1].id&&!getenv("__NV_PRIME_RENDER_OFFLOAD")&&!getenv("__GLX_VENDOR_LIBRARY_NAME"));
  check(lab::acceptsRenderer(nullptr,"Mesa","llvmpipe"));
  check(lab::acceptsRenderer(&hybrid[1],"NVIDIA Corporation","NVIDIA GeForce RTX"));
  check(!lab::acceptsRenderer(&hybrid[1],"Intel","Mesa Intel Graphics"));
  check(lab::acceptsRenderer(&hybrid[0],"AMD","AMD Radeon"));
  for(auto name:{"","llvmpipe (LLVM 21)","softpipe","swrast","Software Rasterizer","ANGLE (SwiftShader)"})
      check(!lab::acceptsRenderer(&hybrid[0],"Mesa",name));
  fs::remove_all(root);std::cout<<"Render nodes, driver selection and software fallback checks passed\n";
 }catch(...){fs::remove_all(root);throw;}
}
