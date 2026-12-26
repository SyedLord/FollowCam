#include <obs.h>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSlider>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QPushButton>
#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <cstdio>
QWidget* makeTestPanel();
#define CHECK(x) do{if(!(x)){printf("RESULT failed line %d\n",__LINE__);return false;}}while(false)
extern "C" __declspec(dllexport) bool runTests(obs_source_t* source, obs_source_t* filter){
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH","C:/Program Files/obs-studio/bin/64bit/platforms");
    qputenv("QT_QPA_PLATFORM","minimal");
    int argc=1;char name[]="test";char* argv[]={name,nullptr};
    QApplication app(argc,argv);
    auto panel=makeTestPanel();panel->resize(340,610);panel->show();
    auto refresh=[](){QEventLoop l;QTimer::singleShot(520,&l,&QEventLoop::quit);l.exec();};
    refresh();
    auto box=panel->findChild<QComboBox*>("camera");
    auto btn=panel->findChild<QPushButton*>("attach");
    auto zoom=panel->findChild<QSlider*>("zoom");
    auto follow=panel->findChild<QCheckBox*>("follow");
    CHECK(box&&btn&&zoom&&follow);
    CHECK(box->currentText()=="test" && btn->isHidden());
    auto status=panel->findChild<QLabel*>("state")->text();
    printf("RESULT Dock status %s\n",status.toUtf8().constData());
    CHECK(status.contains("Face detected"));
    zoom->setValue(55);follow->click();refresh();
    auto s=obs_source_get_settings(filter);
    CHECK(obs_data_get_double(s,"zoom")==2.75 && !obs_data_get_bool(s,"follow"));
    obs_data_release(s);
    s=obs_data_create();obs_data_set_double(s,"zoom",2);obs_data_set_bool(s,"follow",true);
    obs_source_update(filter,s);obs_data_release(s);refresh();
    CHECK(zoom->value()==40&&follow->isChecked());
    auto second=obs_source_create("offline_sample","camera two",nullptr,nullptr);
    for(int i=0;i<4&&box->findText("camera two")<0;i++)refresh();
    CHECK(box->findText("camera two")>0);
    box->setCurrentIndex(box->findText("camera two"));CHECK(!btn->isHidden());
    btn->click();btn->click();refresh();
    CHECK(obs_source_filter_count(second)==1 && obs_source_filter_count(source)==1);
    auto f=obs_source_get_filter_by_name(second,"FollowCam - Face Tracking");CHECK(f);
    obs_source_set_enabled(f,false);refresh();CHECK(!btn->isHidden());
    btn->click();CHECK(obs_source_enabled(f) && obs_source_filter_count(second)==1);
    obs_source_filter_remove(second,f);obs_source_release(f);refresh();CHECK(!btn->isHidden());
    obs_source_remove(second);obs_source_release(second);
    delete panel;
    printf("RESULT Dock PASS: existing, bidirectional sync, add, isolation, bypass, removal\n");
    return true;
}
