#include <obs.h>
#include <util/platform.h>
#include <windows.h>
#include <atomic>
#include <fstream>
#include <vector>
#include <string>
std::atomic<int> center{-1}, count{0},frames{0};
void output(void*,video_data* d){
    int xsum=0,n=0;
    for(int y=0;y<180;y++){
        auto row=d->data[0]+y*d->linesize[0];
        for(int x=0;x<320;x++){
            auto p=row+x*4;
            if(p[0]>200 && p[1]<35 && p[2]>200){xsum+=x;n++;}
        }
    }
    center=n?xsum/n:-1;count=n;frames++;
}
int main(int argc,char** argv){
    SetDllDirectoryW(L"C:\\Program Files\\obs-studio\\bin\\64bit"); if(!LoadLibraryW(L"C:\\Program Files\\obs-studio\\bin\\64bit\\obs.dll")){printf("error obs %lu\n",GetLastError());return 7;}
    std::string root=argv[1],dir=argv[2];
    if(!obs_startup("en-US",nullptr,nullptr))return 1;
    obs_video_info v{};
    v.adapter=1;v.graphics_module="libobs-d3d11";
    v.fps_num=60;v.fps_den=1;
    v.base_width=1920;v.base_height=1080;v.output_width=320;v.output_height=180;v.scale_type=OBS_SCALE_BILINEAR;
    v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_SRGB;v.range=VIDEO_RANGE_FULL;
    if(obs_reset_video(&v)!=0)return 2;
    obs_module_t* mod=nullptr;
    if(obs_open_module(&mod,(dir+"/bin/64bit/followcam.dll").c_str(),(dir+"/data").c_str())!=0 || !obs_init_module(mod))return 3;
    obs_source_info info{};
    info.type=OBS_SOURCE_TYPE_INPUT; info.id="offline_sample";info.output_flags=OBS_SOURCE_ASYNC_VIDEO;
    info.get_name=[](void*){return "sample";};
    info.create=[](obs_data_t*,obs_source_t* s)->void*{return s;};info.destroy=[](void*){};
    obs_register_source(&info);
    auto src=obs_source_create(info.id,"test",nullptr,nullptr);
    auto filter=obs_source_create("followcam_filter","test filter",nullptr,nullptr);
    if(!src||!filter)return 4;
    obs_source_filter_add(src,filter);
    obs_set_output_source(0,src);
    obs_add_raw_video_callback(nullptr,output,nullptr);
    std::vector<unsigned char> photo(320*180*4);
    if(!std::ifstream(root+"/build/test.bgra",std::ios::binary).read((char*)photo.data(),photo.size()))return 5;
    obs_source_frame frame{};
    frame.format=VIDEO_FORMAT_BGRA;frame.width=1920;frame.height=1080;frame.linesize[0]=7680;frame.full_range=true;
    bool ok=true;
    for(int stage=0;stage<4;stage++){
        if(stage==2)std::fill(photo.begin(),photo.end(),0);
        if(stage==3)obs_source_set_enabled(filter,false);
        auto img=photo;
        int cx=stage==0?80:240;
        for(int y=86;y<94;y++)for(int x=cx-4;x<cx+4;x++){
            auto p=&img[(y*320+x)*4];p[0]=p[2]=p[3]=255;p[1]=0;
        }
        std::vector<unsigned char> hd(1920*1080*4);
        for(int y=0;y<1080;y++)for(int x=0;x<1920;x++){
            auto pixel=&hd[(y*1920+x)*4];
            memcpy(pixel,&img[(y/6*320+x/6)*4],3);
            pixel[3]=255;
        }
        frame.data[0]=hd.data();
        for(int i=0;i<55;i++){frame.timestamp=os_gettime_ns();obs_source_output_video(src,&frame);Sleep(24);}
        printf("RESULT stage %d center %d area %d frames %d\n",stage,center.load(),count.load(),frames.load());
        ok &= stage==3?(center>230 && count==64):(center>135 && center<185 && count>=196 && count<=324);
        if(stage==0 && getenv("FC_DOCK_TEST")){
            auto dll=LoadLibraryA((root+"/build/docktest.dll").c_str());
            auto check=reinterpret_cast<bool(*)(obs_source_t*,obs_source_t*)>(GetProcAddress(dll,"runTests"));
            if(!check||!check(src,filter))return 9;
        }
        if(stage==0)for(int y=0;y<180;y++)for(int x=0;x<160;x++)for(int c=0;c<4;c++)
            std::swap(photo[(320*y+x)*4+c],photo[(320*y+319-x)*4+c]);
    }
    obs_remove_raw_video_callback(output,nullptr);
    obs_set_output_source(0,nullptr);
    obs_source_filter_remove(src,filter);
    obs_source_release(filter);obs_source_release(src);
    obs_shutdown();
    return ok?0:6;
}




