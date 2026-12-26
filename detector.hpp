#pragma once
#define ORT_API_MANUAL_INIT
#include <onnxruntime_cxx_api.h>
#include <windows.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <array>

struct Face { float x=.5f, y=.5f, size=0, confidence=0; };
struct Preview {
    static constexpr int W=320, H=192;
    std::vector<float> pixels = std::vector<float>(W*H*3);
    float width=W,height=H;
    void read(const unsigned char* bgra, unsigned pitch, unsigned w, unsigned h) {
        if(width!=w || height!=h) std::fill(pixels.begin(),pixels.end(),0.f); width=float(w); height=float(h);
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x) {
            auto p=bgra+y*pitch+x*4;
            for(int c=0;c<3;c++) pixels[c*W*H+y*W+x]=p[c];
        }
    }
};
inline void initRuntime(const wchar_t* dll) {
    static HMODULE module=LoadLibraryExW(dll,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!module) throw std::runtime_error("Unable to load FollowCam ONNX Runtime");
    auto base=reinterpret_cast<decltype(&OrtGetApiBase)>(GetProcAddress(module,"OrtGetApiBase"));
    if(!base || !base()->GetApi(ORT_API_VERSION)) throw std::runtime_error("Incompatible ONNX Runtime");
    Ort::InitApi(base()->GetApi(ORT_API_VERSION));
}
struct Detector {
    Ort::Env env{ORT_LOGGING_LEVEL_ERROR,"FollowCam"};
    Ort::Session session{nullptr};
    Ort::MemoryInfo mem=Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault);
    Detector(const wchar_t* model) {
        Ort::SessionOptions options;
        options.SetIntraOpNumThreads(1).SetInterOpNumThreads(1);
        options.AddConfigEntry("session.intra_op.allow_spinning","0");
        session=Ort::Session(env,model,options);
    }
    Face find(Preview& p, Face previous={}) {
        const char* outputs[]={"cls_8","cls_16","cls_32","obj_8","obj_16","obj_32","bbox_8","bbox_16","bbox_32"};
        const char* inputs[]={"input"};
        const int64_t shape[]={1,3,Preview::H,Preview::W};
        auto tensor=Ort::Value::CreateTensor<float>(mem,p.pixels.data(),p.pixels.size(),shape,4);
        auto result=session.Run(Ort::RunOptions{nullptr},inputs,&tensor,1,outputs,9);
        Face best; float rank=-1;
        for(int k=0;k<3;k++){
            int stride=8<<k, cols=Preview::W/stride, rows=Preview::H/stride;
            auto cls=result[k].GetTensorData<float>();
            auto obj=result[k+3].GetTensorData<float>();
            auto box=result[k+6].GetTensorData<float>();
            for(int i=0;i<cols*rows;i++){
                float confidence=std::sqrt(std::clamp(cls[i],0.f,1.f)*std::clamp(obj[i],0.f,1.f));
                if(!(confidence>.72f)) continue;
                auto b=box+i*4;
                Face f{(i%cols+b[0])*stride/p.width,(i/cols+b[1])*stride/p.height,
                    std::exp(b[2])*stride/p.width,confidence};
                if(f.x<0 || f.x>1 || f.y<0 || f.y>1 || f.size<.035f) continue;
                float score=confidence+.5f*f.size;
                if(previous.size>0) score-=1.25f*std::hypot(f.x-previous.x,f.y-previous.y);
                if(score>rank){best=f;rank=score;}
            }
        }
        return best;
    }
};
struct Framing {
    float x=.5f,y=.5f,tx=.5f,ty=.5f;
    void step(Face face,float dt,float zoom,float response,float dead,float position) {
        if(face.size>0){
            float destY=face.y+(.5f-position)/zoom;
            if(std::abs(face.x-tx)>dead/zoom) tx=face.x;
            if(std::abs(destY-ty)>dead/zoom) ty=destY;
        }
        float weight=1-std::exp(-response*std::clamp(dt,0.f,.1f));
        float edge=.5f/zoom;
        auto move=[&](float value,float target){
            return std::clamp(value+weight*(std::clamp(target,edge,1-edge)-value),edge,1-edge);
        };
        x=move(x,tx); y=move(y,ty);
    }
};

