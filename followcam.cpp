// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-module.h>
#include "detector.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <filesystem>
#include <atomic>
#include <memory>
#include <util/platform.h>

void registerFollowCamDock();

OBS_DECLARE_MODULE()
MODULE_EXPORT const char* obs_module_description(void) { return "FollowCam - local fixed zoom face tracking"; }

namespace {
std::filesystem::path file(const char* name){
    std::unique_ptr<char,decltype(&bfree)> path(obs_module_file(name),bfree);
    if(!path) throw std::runtime_error(name);
    return std::filesystem::absolute(std::filesystem::u8path(path.get()));
}
struct Filter {
    obs_source_t* source;
    gs_texrender_t *full=nullptr,*thumbnail=nullptr;
    gs_stagesurf_t* staging=nullptr;
    bool rendered=false,pending=false;
    unsigned pw=0,ph=0;
    float elapsed=1;
    std::atomic<float> zoom{2},speed{7},dead{.04f},position{.43f};
    std::atomic<int> rate{10};
    std::atomic<bool> follow{true};
    Framing frame;
    std::mutex lock;
    std::condition_variable signal;
    Preview preview;
    Face latest;
    std::atomic<uint64_t> lastDetection{0};
    std::atomic<bool> failed{false};
    bool stop=false,ready=false;
    std::thread worker;
    explicit Filter(obs_source_t* context):source(context){}
    void update(obs_data_t* s){
        zoom=std::clamp((float)obs_data_get_double(s,"zoom"),1.f,5.f);
        rate=std::clamp((int)obs_data_get_int(s,"rate"),5,20);
        speed=std::clamp((float)obs_data_get_double(s,"speed"),1.f,20.f);
        dead=std::clamp((float)obs_data_get_double(s,"dead"),0.f,15.f)*.01f;
        position=std::clamp((float)obs_data_get_double(s,"position"),25.f,65.f)*.01f;
        follow=obs_data_get_bool(s,"follow");
    }
    void run(){
        try{
            Detector detector(file("yunet.onnx").c_str());
            Preview input;
            Face last;
            int misses=0;
            blog(LOG_INFO,"[FollowCam] YuNet ready, CPU worker, 320x192");
            for(;;){
                {
                    std::unique_lock guard(lock);
                    signal.wait(guard,[&]{return stop || ready;});
                    if(stop) break;
                    std::swap(input,preview);
                    ready=false;
                }
                auto found=detector.find(input,last);
                if(found.size){last=found;misses=0;}
                else if(++misses>rate) last={};
                std::lock_guard guard(lock);
                latest=found;
                lastDetection=os_gettime_ns();
            }
        }catch(const std::exception& e){failed=true;blog(LOG_ERROR,"[FollowCam] Detector failed: %s",e.what());}
    }
    static void status(void* data, calldata_t* result){
        auto& f=*static_cast<Filter*>(data);
        std::lock_guard guard(f.lock);
        const auto stamp=f.lastDetection.load();
        int state=f.failed ? -1 : (!stamp || os_gettime_ns()-stamp>1400000000ULL) ? 0 : f.latest.size>0 ? 2 : 1;
        calldata_set_int(result,"state",state);
    }
    ~Filter(){
        {std::lock_guard guard(lock);stop=true;}
        signal.notify_one();
        if(worker.joinable())worker.join();
        obs_enter_graphics();
        if(full)gs_texrender_destroy(full);
        if(thumbnail)gs_texrender_destroy(thumbnail);
        if(staging)gs_stagesurface_destroy(staging);
        obs_leave_graphics();
    }
    void tick(float dt){
        elapsed+=dt;
        rendered=false;
        if(full)gs_texrender_reset(full);
        if(thumbnail)gs_texrender_reset(thumbnail);
        Face f;
        {std::lock_guard guard(lock); f=latest;}
        if(follow) frame.step(f,dt,zoom,speed,dead,position);
        else frame={};
    }
    static void clear(unsigned w,unsigned h){
        vec4 color{};
        gs_clear(GS_CLEAR_COLOR,&color,0,0);
        gs_ortho(0,float(w),0,float(h),-100,100);
    }
    static void draw(gs_texture_t* texture,unsigned x,unsigned y,unsigned w,unsigned h,unsigned outW,unsigned outH){
        auto effect=obs_get_base_effect(OBS_EFFECT_DEFAULT);
        gs_effect_set_texture(gs_effect_get_param_by_name(effect,"image"),texture);
        gs_matrix_push();
        gs_matrix_scale3f(float(outW)/w,float(outH)/h,1);
        while(gs_effect_loop(effect,"Draw"))gs_draw_sprite_subregion(texture,0,x,y,w,h);
        gs_matrix_pop();
    }
    void sample(gs_texture_t* tex,unsigned w,unsigned h){
        if(!follow || zoom<=1){pending=false;return;}
        if(pending){
            // Read the previous tick's thumbnail texture, never the full camera surface.
            uint8_t* data=nullptr; uint32_t pitch=0;
            if(gs_stagesurface_map(staging,&data,&pitch)){
                {
                    std::lock_guard guard(lock);
                    preview.read(data,pitch,pw,ph);
                    ready=true;
                }
                gs_stagesurface_unmap(staging);
                signal.notify_one();
            }
            pending=false;
        }
        if(elapsed<1.f/rate)return;
        elapsed=0;
        constexpr unsigned W=Preview::W,H=Preview::H;
        if(!thumbnail)thumbnail=gs_texrender_create(GS_BGRA,GS_ZS_NONE);
        if(!staging)staging=gs_stagesurface_create(W,H,GS_BGRA);
        if(!thumbnail||!staging||!gs_texrender_begin(thumbnail,W,H))return;
        clear(W,H);
        float scale=std::min(float(W)/w,float(H)/h);
        unsigned nw=std::clamp(unsigned(w*scale+.5f),1u,W),nh=std::clamp(unsigned(h*scale+.5f),1u,H);
        pw=nw;ph=nh;
        draw(tex,0,0,w,h,pw,ph);
        gs_texrender_end(thumbnail);
        gs_stage_texture(staging,gs_texrender_get_texture(thumbnail));
        pending=true;
    }
    void render(){
        auto target=obs_filter_get_target(source);
        auto parent=obs_filter_get_parent(source);
        if(!target||!parent)return;
        unsigned w=obs_source_get_base_width(target), h=obs_source_get_base_height(target);
        if(!w||!h)return;
        if(!full)full=gs_texrender_create(GS_RGBA,GS_ZS_NONE);
        if(!rendered){
            if(!full||!gs_texrender_begin(full,w,h)){obs_source_skip_video_filter(source);return;}
            gs_blend_state_push();
            gs_blend_function_separate(GS_BLEND_SRCALPHA,GS_BLEND_INVSRCALPHA,GS_BLEND_ONE,GS_BLEND_INVSRCALPHA);
            clear(w,h);
            auto flags=obs_source_get_output_flags(parent);
            if(target==parent && !(flags&(OBS_SOURCE_ASYNC|OBS_SOURCE_CUSTOM_DRAW)))obs_source_default_render(target);
            else obs_source_video_render(target);
            gs_blend_state_pop();
            gs_texrender_end(full);
            rendered=true;
            sample(gs_texrender_get_texture(full),w,h);
        }
        float z=zoom;
        unsigned cw=std::max(1u,unsigned(w/z+.5f)),ch=std::max(1u,unsigned(h/z+.5f));
        unsigned x=unsigned(std::clamp(std::round(frame.x*w-cw*.5f),0.f,float(w-cw)));
        unsigned y=unsigned(std::clamp(std::round(frame.y*h-ch*.5f),0.f,float(h-ch)));
        draw(gs_texrender_get_texture(full),x,y,cw,ch,w,h);
    }
};
obs_properties_t* properties(void*){
    auto p=obs_properties_create();
    obs_properties_add_bool(p,"follow","Follow face");
    obs_properties_add_float_slider(p,"zoom","Locked zoom (x)",1,5,.05);
    obs_properties_add_int_slider(p,"rate","Detections per second",5,20,1);
    obs_properties_add_float_slider(p,"speed","Follow speed",1,20,.5);
    obs_properties_add_float_slider(p,"dead","Dead zone (%)",0,15,.5);
    obs_properties_add_float_slider(p,"position","Face height from top (%)",25,65,1);
    return p;
}
}
bool obs_module_load(void){
    try{initRuntime(file("followcam-ort.dll").c_str());file("yunet.onnx");}
    catch(const std::exception& e){blog(LOG_ERROR,"[FollowCam] Missing dependency: %s",e.what());return false;}
    obs_source_info info{};
    info.id="followcam_filter";
    info.type=OBS_SOURCE_TYPE_FILTER;
    info.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW;
    info.get_name=[](void*){return "FollowCam - Face Tracking";};
    info.get_defaults=[](obs_data_t* s){
        obs_data_set_default_bool(s,"follow",true);
        obs_data_set_default_double(s,"zoom",2);
        obs_data_set_default_int(s,"rate",10);
        obs_data_set_default_double(s,"speed",7);
        obs_data_set_default_double(s,"dead",4);
        obs_data_set_default_double(s,"position",43);
    };
    info.get_properties=properties;
    info.create=[](obs_data_t* s,obs_source_t* src)->void*{
        try{
            auto filter=std::make_unique<Filter>(src);
            filter->update(s);
            filter->worker=std::thread(&Filter::run,filter.get());
            proc_handler_add(obs_source_get_proc_handler(src),"void followcam_status(out int state)",Filter::status,filter.get());
            return filter.release();
        }catch(const std::exception& e){blog(LOG_ERROR,"[FollowCam] %s",e.what());return nullptr;}
    };
    info.destroy=[](void* f){delete static_cast<Filter*>(f);};
    info.update=[](void* f,obs_data_t* s){static_cast<Filter*>(f)->update(s);};
    info.video_tick=[](void* f,float dt){static_cast<Filter*>(f)->tick(dt);};
    info.video_render=[](void* f,gs_effect_t*){static_cast<Filter*>(f)->render();};
    obs_register_source(&info);
    registerFollowCamDock();
    blog(LOG_INFO,"[FollowCam] Filter registered");
    return true;
}

