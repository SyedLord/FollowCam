#include "detector.hpp"
#include <chrono>
#include <fstream>
#include <filesystem>
#include <cassert>
int main() try {
    namespace fs=std::filesystem;
    auto dir=fs::absolute("dist/followcam/data");
    initRuntime((dir/"followcam-ort.dll").c_str());
    Detector detector((dir/"yunet.onnx").c_str());
    Preview p;
    assert(!detector.find(p).size);
    std::vector<unsigned char> img(320*180*4);
    assert(std::ifstream("build/test.bgra",std::ios::binary).read((char*)img.data(),img.size()));
    p.read(img.data(),1280,320,180);
    auto f=detector.find(p);
    printf("left x %.3f y %.3f confidence %.3f\n",f.x,f.y,f.confidence);
    assert(f.size>0 && f.x<.4);
    Framing track;
    for(int i=0;i<60;i++)track.step(f,1.f/60,2,8,.03f,.45f);
    assert(track.x>=.25f && track.x<.4f);
    for(int y=0;y<180;y++)for(int x=0;x<160;x++)for(int c=0;c<4;c++)
        std::swap(img[(320*y+x)*4+c],img[(320*y+319-x)*4+c]);
    p.read(img.data(),1280,320,180);
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<100;i++) f=detector.find(p);
    printf("right x %.3f y %.3f confidence %.3f, mean %.2f ms\n",f.x,f.y,f.confidence,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/100);
    assert(f.size>0 && f.x>.6);
    for(int i=0;i<120;i++)track.step(f,1.f/60,2,8,.03f,.45f);
    assert(track.x>.6f && track.x<=.75f);
    float hold=track.x;
    track.step({},.1f,2,8,.03f,.45f);
    assert(std::abs(hold-track.x)<.001f);
    track.step(f,.1f,1,8,.03f,.45f);
    assert(track.x==.5f && track.y==.5f);
}
catch (const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
