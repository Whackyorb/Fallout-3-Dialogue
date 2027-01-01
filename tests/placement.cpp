#include "hud_bounds.h"
#include <cassert>
#include <cstring>
#include <map>
#include <string>

using namespace f3::ui;

namespace {
std::map<std::string,Box> boxes;
std::map<std::string,double> values;
const std::string group="root.BottomCenterGroup_mc";
const std::string sub=group+".SubtitleText_mc";
const std::string speaker=sub+".SpeakerName_tf", body=sub+".SubtitleText_tf";
const std::string hp="root.LeftMeters_mc.HPMeter_mc";
Box last;
Listener* hud;
bool preview, emptyText;
void toString(Root*,Value* v,const char* text) {
    v->type=6;
    v->object=const_cast<char*>(text);
}
void callback(Root*,Value* v,Listener* listener,void*) {
    v->type=11;
    v->object=listener;
}
bool get(Root* r,Value* v,const char* path) {
    const std::string key=path;
    if (key=="root" || key==hp || key==sub || (key=="root.btLayer" && preview)) {
        v->type=10;
        v->object=r;
    } else if (key.ends_with(".text")) {
        toString(r,v,emptyText ? " " : "A visible line.");
    } else if (key.ends_with(".visible")) {
        v->type=2;
        v->boolean=values[key]!=0;
    } else {
        v->type=5;
        if (key=="root.f3Rect.x") v->number=last.x;
        else if (key=="root.f3Rect.y") v->number=last.y;
        else if (key=="root.f3Rect.width") v->number=last.w;
        else if (key=="root.f3Rect.height") v->number=last.h;
        else if (values.count(key)) v->number=values.at(key);
        else return false;
    }
    return true;
}
bool set(Root*,const char* path,const Value* v,U32) {
    assert(!std::strcmp(path,"root.f3Rect") && v->object==&last);
    return true;
}
bool invoke(Root* r,const char* path,Value* result,const Value* args,U32 n) {
    std::string key=path;
    if (key=="root.addEventListener") {
        assert(n==4 && !std::strcmp(args[0].asString(),"enterFrame") && args[3].integer < -100);
        hud=static_cast<Listener*>(args[1].object);
        return true;
    }
    assert(key.ends_with(".getBounds") && n==1 && args->object==r);
    last=boxes.at(key.substr(0,key.size()-10));
    result->type=8;
    result->object=&last;
    return true;
}
void show(const std::string& name) {
    values[name+".visible"]=1;
    values[name+".alpha"]=1;
}
}

int main() {
    void* methods[0x3a]{};
    methods[0x2c]=reinterpret_cast<void*>(toString);
    methods[0x30]=reinterpret_cast<void*>(callback);
    methods[0x31]=reinterpret_cast<void*>(set);
    methods[0x32]=reinterpret_cast<void*>(get);
    methods[0x39]=reinterpret_cast<void*>(invoke);
    Root root{methods};
    View view{{},&root};
    Args args{nullptr,&view,nullptr,nullptr,nullptr,0};
    prepareHUD();
    watchHUD(&view);
    assert(hud);
    auto run=[&](){ hud->methods->invoke(hud,&args); };
    auto refresh=[&](){ hudLayout.advance(true,true); run(); };
    show("root"); show(group); show(sub); show(body); show(speaker);
    boxes[body]={365,558,550,138.5};
    boxes[speaker]={612,534,56,32};
    values[body+".width"]=550;
    values[body+".height"]=138.5;
    values[body+".textWidth"]=210;
    values[body+".textHeight"]=28;
    // The private preview movie cannot consume the live HUD request.
    preview=true;
    refresh();
    assert(!hudLayout.published && hudLayout.request);
    preview=false;
    run();
    assert(hudLayout.occupied.count==2);
    auto offset=[](Box b) {
        Shift d{};
        assert(hudLayout.resolve(b,d));
        return d;
    };
    Box row{492,532,296,36};
    auto above=offset(row);
    assert(!above.x && above.y==-40);
    assert(!offset({370,562,100,22}).x && !offset({370,562,100,22}).y);
    assert(!offset({492,600,296,36}).y); // ignore empty subtitle lines
    values[sub+".visible"]=0;
    refresh();
    assert(!hudLayout.occupied.count && !offset(row).y);
    show(sub);
    emptyText=true;
    refresh();
    assert(!hudLayout.occupied.count);
    emptyText=false;
    // A scaled and moved caption has a narrower screen-space collision box.
    boxes[body]={100,150,275,69.25};
    values[speaker+".alpha"]=0;
    refresh();
    auto& measured=hudLayout.occupied.items[0];
    assert(hudLayout.occupied.count==1 && measured.x==184 && measured.w==107 && measured.h==16);
    assert(offset({180,146,100,18}).y==-20);
    show("root.LeftMeters_mc");
    show(hp);
    boxes[hp]={20,15,238,37};
    refresh();
    auto below=offset({0,10,300,40});
    assert(below.x==0 && below.y==48);
    auto side=offset({252,24,300,40});
    assert(side.x==12 && !side.y);
    for(int i=0;i<8;++i) hudLayout.advance(true,true);
    assert(!offset({252,24,300,40}).x); // no stale HUD geometry

    // A live radiation notification and the objective list can both
    // displace the selected reply. Ignore idle pooled objective artwork.
    const std::string rads="root.LeftMeters_mc.RadsMeter_mc";
    const std::string notices="root.HUDNotificationsGroup_mc";
    const std::string objectives=notices+".ObjectiveUpdates_mc";
    show(rads); show(notices); show(objectives);
    boxes[rads]={600,350,120,30};
    boxes[objectives]={330,350,220,30};
    refresh();
    assert(offset({600,350,120,30}).y && !offset({330,350,220,30}).y);
    values[objectives+".ShownObjectivesV.length"]=1;
    refresh();
    assert(offset({330,350,220,30}).y);
    values[notices+".visible"]=0;
    refresh();
    assert(!offset({330,350,220,30}).y);

    // Exercise all sibling lists, including their final entries.
    const std::string right="root.RightMeters_mc", center="root.CenterGroup_mc", top="root.TopCenterGroup_mc";
    for (auto& parent : {right,center,top}) show(parent);
    for (auto& name : {right+".ActionPointMeter_mc",right+".HUDActiveEffectsWidget_mc",
                       center+".RolloverWidget_mc",top+".EnemyHealthMeter_mc"}) {
        show(name);
        boxes[name]={50,350,100,30};
    }
    const auto before=hudLayout.occupied.count;
    refresh();
    assert(hudLayout.occupied.count==before+4);
    values[right+".visible"]=0;
    refresh();
    assert(hudLayout.occupied.count==before+2);

    Occupied crowded{};
    crowded.add({0,0,1280,200});
    crowded.add({0,200,300,520});
    crowded.add({0,0,0,0});
    crowded.add({1400,50,100,150});
    Shift d=crowded.offset({250,170,200,80});
    assert(crowded.count==2 && d.x==56 && d.y==36);
    // A clear slot never moves, even if it is closer than the desired gap.
    assert(!crowded.offset({301,201,200,80}).x && !crowded.offset({301,201,200,80}).y);
    // A gap between two visible panels can be exactly one row tall.
    Occupied tight{};
    tight.add({0,0,1280,490});
    tight.add({0,526,1280,194});
    Shift fit=tight.offset(row);
    assert(!fit.x && fit.y==-42);
    // If the whole screen is covered, keep scale and position stable.
    Occupied full{};
    full.add({0,0,1280,720});
    assert(!full.offset(row).x && !full.offset(row).y);
}
