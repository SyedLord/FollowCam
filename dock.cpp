// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-frontend-api.h>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSlider>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QTimer>
#include <QtCore/QPointer>
#include <QtCore/QSignalBlocker>
#include <QtWidgets/QAbstractItemView>
#include <array>
#include <algorithm>
#include <memory>
#include <vector>
#include <cstring>

namespace {
struct Release { void operator()(obs_source_t* s) const { if(s)obs_source_release(s); } };
using Source=std::unique_ptr<obs_source_t,Release>;
using Settings=std::unique_ptr<obs_data_t,decltype(&obs_data_release)>;
Source findFilter(obs_source_t* src){
    Source result;
    if(src)obs_source_enum_filters(src,[](obs_source_t*,obs_source_t* f,void* ptr){
        auto& found=*static_cast<Source*>(ptr);
        if(!found && !strcmp(obs_source_get_unversioned_id(f),"followcam_filter"))
            found.reset(obs_source_get_ref(f));
    },&result);
    return result;
}
struct Entry { QString name,uuid; bool camera; };
struct Param {
    const char *key,*name,*unit;
    int min,max,divisor;
    QSlider* bar=nullptr;
    QLabel* value=nullptr;
    QString format(int tick)const{
        return QString::number(double(tick)/divisor,'f',divisor==20?2:divisor==2?1:0)+unit;
    }
};
class Panel final:public QWidget {
    QComboBox *sources=new QComboBox;
    QLabel *status=new QLabel;
    QPushButton *attach=new QPushButton;
    QCheckBox *follow=new QCheckBox("Follow face");
    QWidget *controls=new QWidget;
    QTimer timer;
    QString selected;
    bool live=false;
    int ticks=0;
    Param items[5]={
        {"zoom","Locked zoom","x",20,100,20},
        {"rate","Detections / sec","",5,20,1},
        {"speed","Follow speed","",2,40,2},
        {"dead","Dead zone","%",0,30,2},
        {"position","Face height from top","%",25,65,1}
    };
    Source current() const{
        if(selected.isEmpty())return {};
        return Source(obs_get_source_by_uuid(selected.toUtf8().constData()));
    }
    void save(){
        if(live)obs_frontend_save();
    }
    void refreshSources(){
        if(sources->view()->isVisible())return;
        std::vector<Entry> entries;
        obs_enum_sources([](void* data,obs_source_t* src){
            if(obs_source_get_type(src)!=OBS_SOURCE_TYPE_INPUT || obs_source_removed(src) ||
                !(obs_source_get_output_flags(src)&OBS_SOURCE_VIDEO))return true;
            const auto id=QString::fromUtf8(obs_source_get_unversioned_id(src));
            static_cast<std::vector<Entry>*>(data)->push_back({
                QString::fromUtf8(obs_source_get_name(src)),QString::fromUtf8(obs_source_get_uuid(src)),
                id=="dshow_input" || id.contains("cam",Qt::CaseInsensitive) || id.contains("camera",Qt::CaseInsensitive)});
            return true;
        },&entries);
        std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){
            return a.camera!=b.camera ? a.camera>b.camera : a.name<b.name;
        });
        if(selected.isEmpty()){
            for(auto& e:entries){
                Source src(obs_get_source_by_uuid(e.uuid.toUtf8().constData()));
                if(findFilter(src.get())){selected=e.uuid;break;}
            }
        }
        bool changed=sources->count()!=int(entries.size()+1);
        for(int i=0;!changed && i<int(entries.size());++i)
            changed=sources->itemData(i+1).toString()!=entries[i].uuid || sources->itemText(i+1)!=entries[i].name;
        QSignalBlocker block(sources);
        if(changed){
            sources->clear();
            sources->addItem("Choose a video source",QString());
            for(auto& e:entries)sources->addItem(e.name,e.uuid);
        }
        int idx=selected.isEmpty()?0:sources->findData(selected);
        sources->setCurrentIndex(std::max(0,idx));
    }
    void message(QString text,const char* color="#aebcca"){
        status->setText(text);
        status->setStyleSheet(QString("color:%1; font-weight:600;").arg(color));
    }
    void sync(){
        auto src=current();
        auto f=findFilter(src.get());
        attach->setVisible(!f||!obs_source_enabled(f.get()));
        attach->setEnabled(bool(src));
        attach->setText(f?"Enable existing filter":"Add FollowCam");
        controls->setVisible(bool(f));
        if(!src){message("Select your camera above");return;}
        if(!f){message("No filter on this source");return;}
        Settings s(obs_source_get_settings(f.get()),obs_data_release);
        QSignalBlocker block(follow);
        follow->setChecked(obs_data_get_bool(s.get(),"follow"));
        for(auto& p:items){
            if(p.bar->isSliderDown())continue;
            QSignalBlocker guard(p.bar);
            int v=qRound(obs_data_get_double(s.get(),p.key)*p.divisor);
            p.bar->setValue(v);
            p.value->setText(p.format(p.bar->value()));
        }
        if(!obs_source_enabled(f.get())){message("Bypassed in Filters","#efba65");return;}
        if(!follow->isChecked()){message("Centered zoom");return;}
        if(items[0].bar->value()<=20){message("Zoom above 1x to follow","#efba65");return;}
        if(!obs_source_showing(src.get())){message("Source off screen");return;}
        calldata_t result;
        calldata_init(&result);
        bool ok=proc_handler_call(obs_source_get_proc_handler(f.get()),"followcam_status",&result);
        int state=(int)calldata_int(&result,"state");
        calldata_free(&result);
        if(!ok||state<0)message("Check detector in OBS log","#efba65");
        else if(state==2)message("●  Face detected","#56d9b2");
        else if(state==1)message("Searching for a face","#efba65");
        else message("Waiting for video");
    }
    void change(const char* key,double value){
        auto src=current();
        auto filter=findFilter(src.get());
        if(!filter)return;
        Settings patch(obs_data_create(),obs_data_release);
        if(!strcmp(key,"follow"))obs_data_set_bool(patch.get(),key,value!=0);
        else if(!strcmp(key,"rate"))obs_data_set_int(patch.get(),key,(long long)value);
        else obs_data_set_double(patch.get(),key,value);
        obs_source_update(filter.get(),patch.get());
        save();
    }
    void enable(){
        auto src=current();
        if(!src)return;
        auto f=findFilter(src.get());
        if(!f){
            QString name="FollowCam - Face Tracking";
            for(int i=2;Source(obs_source_get_filter_by_name(src.get(),name.toUtf8().constData()));++i)
                name=QString("FollowCam - Face Tracking %1").arg(i);
            f.reset(obs_source_create_private("followcam_filter",name.toUtf8().constData(),nullptr));
            if(!f){message("Could not create filter","#efba65");return;}
            obs_source_filter_add(src.get(),f.get());
        }
        obs_source_set_enabled(f.get(),true);
        save();sync();
    }
    static void collection(obs_data_t* data,bool saving,void* ptr){
        auto self=static_cast<Panel*>(ptr);
        if(saving)obs_data_set_string(data,"followcam_source_uuid",self->selected.toUtf8().constData());
        else {
            self->selected=QString::fromUtf8(obs_data_get_string(data,"followcam_source_uuid"));
            self->ticks=0;
        }
    }
    static void eventCb(enum obs_frontend_event event,void* ptr){
        auto self=static_cast<Panel*>(ptr);
        if(event==OBS_FRONTEND_EVENT_EXIT){self->timer.stop();self->detach();}
    }
    void detach(){
        if(!live)return;
        live=false;
        obs_frontend_remove_event_callback(eventCb,this);
        obs_frontend_remove_save_callback(collection,this);
    }
public:
    explicit Panel(bool inObs):live(inObs){
        setObjectName("FollowCamPanel");
        auto outer=new QVBoxLayout(this);
        outer->setContentsMargins(0,0,0,0);
        auto scroll=new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        auto body=new QWidget;
        auto main=new QVBoxLayout(body);
        main->setContentsMargins(12,10,12,12);
        main->setSpacing(8);
        auto title=new QLabel("CAMERA SOURCE");
        title->setStyleSheet("font-size:11px;font-weight:700;color:#92a9bc;");
        main->addWidget(title);
        sources->setObjectName("camera");
        sources->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        sources->setMinimumContentsLength(14);
        main->addWidget(sources);
        status->setObjectName("state");
        main->addWidget(status);
        attach->setObjectName("attach");
        attach->setStyleSheet("QPushButton:enabled {background:#47c9a6;color:#102d2a;border-radius:5px;padding:7px;font-weight:600;} QPushButton:hover{background:#62dfbd;}");
        main->addWidget(attach);
        auto layout=new QVBoxLayout(controls);
        layout->setContentsMargins(0,0,0,0);
        layout->setSpacing(6);
        follow->setObjectName("follow");
        layout->addWidget(follow);
        for(auto& p:items){
            auto row=new QHBoxLayout;
            row->addWidget(new QLabel(p.name));
            row->addStretch();
            p.value=new QLabel;
            row->addWidget(p.value);
            layout->addLayout(row);
            p.bar=new QSlider(Qt::Horizontal);
            p.bar->setRange(p.min,p.max);
            p.bar->setObjectName(p.key);
            p.bar->setAccessibleName(p.name);
            layout->addWidget(p.bar);
            connect(p.bar,&QSlider::valueChanged,this,[this,&p](int v){
                p.value->setText(p.format(v));change(p.key,double(v)/p.divisor);
            });
            if(&p==&items[0]||&p==&items[1]){
                bool zoom=&p==&items[0];
                auto shortcuts=new QHBoxLayout;
                shortcuts->setSpacing(4);
                for(int i=0;i<(zoom?4:3);i++){
                    int v=zoom?std::array<int,4>{30,40,50,60}[i]:std::array<int,3>{5,10,15}[i];
                    auto btn=new QPushButton(zoom?QString::number(v/20.)+"x":QStringList{"Eco","Balanced","Fast"}[i]);
                    btn->setToolTip(p.format(v)+(zoom?" locked zoom":" detections per second"));
                    btn->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
                    btn->setMinimumWidth(zoom?36:55);
                    connect(btn,&QPushButton::clicked,this,[bar=p.bar,v]{bar->setValue(v);});
                    shortcuts->addWidget(btn,zoom||i!=1?2:3);
                }
                layout->addLayout(shortcuts);
            }
        }
        auto reset=new QPushButton("Reset framing & tracking");
        layout->addWidget(reset);
        connect(reset,&QPushButton::clicked,this,[this]{
            int i=0;for(auto& p:items)p.bar->setValue(std::array<int,5>{40,10,14,8,86}[i++]);
            follow->setChecked(true);
        });
        main->addWidget(controls);
        main->addStretch();
        scroll->setWidget(body);outer->addWidget(scroll);
        connect(sources,&QComboBox::currentIndexChanged,this,[this](int i){
            selected=sources->itemData(i).toString();save();sync();
        });
        connect(attach,&QPushButton::clicked,this,[this]{enable();});
        connect(follow,&QCheckBox::toggled,this,[this](bool on){change("follow",on);});
        if(live){
            obs_frontend_add_save_callback(collection,this);
            obs_frontend_add_event_callback(eventCb,this);
        }
        connect(&timer,&QTimer::timeout,this,[this]{
            if(!isVisible()){ticks=0;return;}
            if(ticks++%4==0)refreshSources();
            sync();
        });
        timer.start(350);
        refreshSources();sync();
    }
    ~Panel() override{detach();}
};
}

void registerFollowCamDock(){
    if(!qobject_cast<QApplication*>(QCoreApplication::instance())||!obs_frontend_get_main_window())return;
    auto panel=new Panel(true);
    if(!obs_frontend_add_dock_by_id("FollowCamDock","FollowCam",panel)){
        delete panel;
        blog(LOG_WARNING,"[FollowCam] Cannot register dock. Filter remains available.");
    }else blog(LOG_INFO,"[FollowCam] Dock registered");
}
#ifdef FOLLOWCAM_TEST
QWidget* makeTestPanel(){return new Panel(false);}
#endif

