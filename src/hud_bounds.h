#pragma once
#include "scaleform.h"

namespace f3::ui {
// Read each clip in the HUD's own callback, after normal menu transforms.
struct HUDReader {
    Root& r;
    const Value& root;
    Occupied& seen;

    struct Path {
        char bytes[160];
        Path(const char* base,const char* suffix) {
            unsigned n=0;
            const char* parts[]={base,suffix};
            for (auto p:parts) {
                while (*p && n<sizeof(bytes)-1) bytes[n++]=*p++;
            }
            bytes[n]=0;
        }
    };
    bool visible(const char* clip) {
        Value v;
        return r.get(&v,Path(clip,".visible").bytes) && v.type==2 && v.boolean &&
               read(r,Path(clip,".alpha").bytes)>0.001;
    }
    void add(const char* clip, bool caption=false) {
        if (!visible(clip)) return;
        Box b{};
        if (!bounds(r,root,Path(clip,".getBounds").bytes,b)) return;
        if (caption) {
            // Both subtitle fields are centred. Their authored bounds also
            // contain empty lines and, for short subtitles, large margins.
            Value text;
            if (!r.get(&text,Path(clip,".text").bytes)) return;
            auto s=text.asString();
            if (!s) return;
            while (*s && static_cast<unsigned char>(*s)<=32) ++s;
            if (!*s) return;
            const double width=read(r,Path(clip,".width").bytes);
            const double height=read(r,Path(clip,".height").bytes);
            const double tw=read(r,Path(clip,".textWidth").bytes);
            const double th=read(r,Path(clip,".textHeight").bytes);
            if (tw>0 && tw+4<width) {
                double w=b.w*(tw+4)/width;
                b.x+=(b.w-w)*.5;
                b.w=w;
            }
            if (th>0 && th+4<height) b.h*= (th+4)/height;
        }
        seen.add(b);
    }

    void child(const char* group, const char* suffix, bool caption=false) {
        add(Path(group,suffix).bytes,caption);
    }

    // Store sibling names together without a pointer table. The final
    // explicit NUL and the string terminator mark the end of the list.
    void group(const char* parent, const char* fields) {
        if (!visible(parent)) return;
        while (*fields) {
            child(parent,fields);
            while (*fields++) {}
        }
    }

    void collect() {
        if (!visible("root")) return;
        constexpr auto bottom="root.BottomCenterGroup_mc";
        if (visible(bottom)) {
            constexpr auto subtitles="root.BottomCenterGroup_mc.SubtitleText_mc";
            if (visible(subtitles)) {
                child(subtitles,".SpeakerName_tf",true);
                child(subtitles,".SubtitleText_tf",true);
            }
            constexpr auto compass="root.BottomCenterGroup_mc.CompassWidget_mc";
            if (visible(compass)) {
                child(compass,".CompassBar_mc");
                child(compass,".CompassBGHolder_mc");
            }
            child(bottom,".CritMeter_mc");
            child(bottom,".PerkVaultBoy_mc");
        }
        group("root.CenterGroup_mc",
              ".HUDCrosshair_mc\0.QuickContainerWidget_mc\0.RolloverWidget_mc\0");
        constexpr auto left="root.LeftMeters_mc";
        if (visible(left)) {
            child(left,".HPMeter_mc");
            child(left,".RadsMeter_mc");
            constexpr auto location="root.LeftMeters_mc.LocationText_mc";
            if (visible(location) && read(r,Path(location,".RegionText.length").bytes)>0)
                child(location,".RegionText");
        }
        group("root.RightMeters_mc",
              ".ActionPointMeter_mc\0.FatigueWarning_mc\0.AmmoCount_mc\0"
              ".FlashLightWidget_mc\0.ExplosiveAmmoCount_mc\0.HUDActiveEffectsWidget_mc\0");
        group("root.TopCenterGroup_mc",".StealthMeter_mc\0.EnemyHealthMeter_mc\0");
        constexpr auto notes="root.HUDNotificationsGroup_mc";
        if (visible(notes)) {
            child(notes,".Messages_mc");
            child(notes,".TutorialText_mc");
            child(notes,".PromptMessageHolder_mc");
            child(notes,".QuestUpdates_mc");
            if (read(r,Path(notes,".ObjectiveUpdates_mc.ShownObjectivesV.length").bytes)>0)
                child(notes,".ObjectiveUpdates_mc");
            child(notes,".QuestVaultBoy_mc");
            child(notes,".XPMeter_mc");
        }
    }
};

inline void hudFrame(Listener*, Args* args) {
    if (!__atomic_load_n(&hudLayout.request,__ATOMIC_ACQUIRE) ||
        !args || !args->movie || !args->movie->root) return;
    Root& r=*args->movie->root;
    Value root, preview;
    if ((r.get(&preview,"root.btLayer") && preview.objectOf(10)) ||
        !r.get(&root,"root") || !root.objectOf(10)) return;
    const U32 stamp=__atomic_exchange_n(&hudLayout.request,0u,__ATOMIC_ACQ_REL);
    if (!stamp) return;
    Occupied obstacles;
    obstacles.count=0;
    HUDReader{r,root,obstacles}.collect();
    hudLayout.publish(stamp,obstacles);
}

// Initialise the process-lifetime HUD callback alongside the dialogue
// callbacks before F4SE can hand us a movie.
inline Dispatch hudDispatch;
inline Listener hudObserver;
inline void prepareHUD() {
    hudDispatch = {[](Listener*,U32){},hudFrame};
    hudObserver = {&hudDispatch,1,nullptr};
}

inline void watchHUD(View* view) {
    if (!view || !view->root || !view->root->methods) return;
    Root& r=*view->root;
    constexpr int needed[]={0x2c,0x30,0x31,0x32,0x39};
    for (int i : needed) if (!r.methods[i]) return;
    Value sub, hp;
    if (!r.get(&sub,"root.BottomCenterGroup_mc.SubtitleText_mc") || !sub.objectOf(10) ||
        !r.get(&hp,"root.LeftMeters_mc.HPMeter_mc") || !hp.objectOf(10)) return;
    listen(r,"root.addEventListener","enterFrame",&hudObserver,-200);
}
}
