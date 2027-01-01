#include "scaleform.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace f3::ui;

namespace {
bool emit, ready, visible, missing, down, wheelVisible;
bool targetLive, attached, shaded, children, failShow;
double scaleX = 1, scaleY = 1, artY = 0;
int loads, lootLoads, draws, presses, stop, row, indexUsed;
double alpha = 1;
Listener *ticker, *pick, *focus;
int focusSounds, confirmations;
bool rejectFocus;
double targetOpacity, heldOpacity, panelX, panelY, panelScale=1, rowHeight=36;
double scales[4] = {1,1,1,1};
int choice=1;
Box chosenBounds{};
bool emittingConfirm, unshaded, confirming, framed, plainVisible=true;
double plainY=0, plainScale=1;
int opacityWrites, colourWrites;
U32 loggedColour, loggedAlpha, loggedBefore, loggedMask;
bool noSource, rejectColour, restoring;
constexpr RGB dim{0.025, 0.4, 0.032};
RGB source{0.07, 1, 0.08}, target=dim;
struct Transform { RGB rgb; double alpha; };
Transform reference, destination, neutral, *swatch;
constexpr RGB white{1,1,1}, dull{0.65,0.65,0.65};
constexpr RGB yellow{0.94,1,0.22}, orange{1,0.5,0}, red{1,0,0};
RGB wheelColours[4] = {dim, source, dim, source};
RGB rows[4] = {white, white, white, white};
RGB entries[4] = {white, white, white, white}, frameTint=white;
int entryWrites;
bool mixed, noFrame, lootReady, noIndicator;
Transform sample;
const char* samplePath;
double widths[] = {140, 723, 210, 110};
int lineCount = 2, viewport, rowWrites;
bool sizing, wrapsWhenNarrow;
constexpr auto sourcePath = "root.Menu_mc.FadeHolder_mc.SpeechChallengeAnim_mc.transform.colorTransform";
constexpr auto targetPath = "root.Menu_mc.FadeHolder_mc.Question.transform.colorTransform";
double* channel(const char* path) {
    if (std::strstr(path,"swatch.redMultiplier")) return &swatch->rgb.red;
    if (std::strstr(path,"swatch.greenMultiplier")) return &swatch->rgb.green;
    if (std::strstr(path,"swatch.blueMultiplier")) return &swatch->rgb.blue;
    return nullptr;
}
const char* const lines[] = {
    "Would you like to trade?", "Could you head to Sanctuary and see if the others need anything before we leave for Diamond City? I need to know what to bring.",
    "No, thanks.", "Sure, let's go."
};

bool same(const char* a, const char* b) { return std::strcmp(a,b) == 0; }
void play(const char* descriptor) {
    if (same(descriptor,"UIMenuFocus")) ++focusSounds;
    else if (same(descriptor,"UIMenuOK")) ++confirmations;
    else assert(false);
}
void record(const char* event, U32 value) {
    if (same(event,"hud-colour-applied")) loggedColour=value;
    if (same(event,"hud-colour-before")) loggedBefore=value;
    if (same(event,"hud-alpha")) loggedAlpha=value;
    if (same(event,"hud-dim-mask")) loggedMask=value;
}
void stringValue(Root*, Value* v, const char* s) { v->type = 6; v->object = const_cast<char*>(s); }
void createValue(Root*, Value* v, const char* name, const Value* args, U32 n) {
    v->object = const_cast<char*>(name);
    if (same(name,"flash.system.ApplicationDomain")) {
        assert(n==1 && args->type==8);
        v->type=8;
    } else if (same(name,"flash.system.LoaderContext")) {
        assert(n==2 && !args[0].boolean && args[1].type==8);
        v->type=8;
    } else if (same(name,"Object") || same(name,"flash.net.URLRequest")) {
        if (n) assert(n == 1 && (same(args[0].asString(),"Workshop_CaravanMenu.swf") || same(args[0].asString(),"HUDMenu.swf")));
        v->type = 8;
    } else if (same(name,"Array")) {
        assert(n == 4);
        for (U32 i=0; i<n; ++i) assert(args[i].type == 8);
        v->type = 9;
    } else {
        assert(same(name,"flash.display.Loader") || same(name,"Shared.AS3.BSUIComponent"));
        v->type = 10;
    }
}
void makeFunction(Root*, Value* v, Listener* fn, void*) {
    v->type = 11;
    v->object = fn;
    ++fn->references;
}
bool get(Root* root, Value* v, const char* path) {
    v->type = 5;
    if (chosenBounds.valid()) {
        if (same(path,"root")) { v->type=10; v->object=root; return true; }
        if (same(path,"root.f3Rect.x")) { v->number=chosenBounds.x; return true; }
        if (same(path,"root.f3Rect.y")) { v->number=chosenBounds.y; return true; }
        if (same(path,"root.f3Rect.width")) { v->number=chosenBounds.w; return true; }
        if (same(path,"root.f3Rect.height")) { v->number=chosenBounds.h; return true; }
    }
    for (int i=0; i<4; ++i) {
        const auto& b = buttons[i];
        if (same(path,paths.indicator) && noIndicator) return false;
        if (same(path,b.border) || same(path,b.field) || same(path,paths.itemName) || same(path,paths.indicator)) {
            v->type=10; v->object=const_cast<char*>(path); return true;
        }
        if (same(path,b.caption)) { stringValue(root,v,lines[i]); return true; }
        if (same(path,b.rowY)) { v->number=i*36; return true; }
        if (same(path,b.rowHeight)) { v->number=rowHeight; return true; }
        if (same(path,b.alpha)) { v->number = alpha; return true; }
        if (same(path,b.textWidth)) { v->number=widths[i]; return true; }
        if (same(path,b.lines)) {
            v->number=i==1 ? lineCount : wrapsWhenNarrow && viewport<maxWidth ? 2 : 1;
            return true;
        }
        if (same(path,replyHost.colour)) {
            neutral={wheelColours[1],heldOpacity};
            v->type=8;
            v->object=&neutral;
            return true;
        }
        if ((i && same(path,b.colour)) || same(path,b.textColour) || same(path,b.rowColour) ||
            same(path,paths.bracketColour)) {
            samplePath=path;
            sample={same(path,b.textColour) ? rows[i] : same(path,b.rowColour) ? entries[i] :
                    same(path,paths.bracketColour) ? frameTint : wheelColours[i], 1};
            v->type=8;
            v->object=&sample;
            return true;
        }
        if (same(path,b.timeline)) { stringValue(root,v,i==choice?"slowHideButton":"hideButton"); return true; }
    }
    if (same(path,paths.lootReady) && !lootReady) return false;
    if (same(path,"root.loaderInfo.applicationDomain")) { v->type=8; v->object=v; }
    else if (same(path,"root.Menu_mc.FadeHolder_mc.f3Hud")) {
        v->type=10;
        v->object=const_cast<char*>("Shared.AS3.BSUIComponent");
    }
    else if (std::strstr(path,".f3Hud.numChildren")) v->number=framed && !noFrame ? 2 : 1;
    else if (std::strstr(path,".itemsShown")) v->number=missing ? 3 : 4;
    else if (std::strstr(path,".shownItemsHeight")) v->number=176;
    else if (std::strstr(path,".selectedIndex")) v->number=indexUsed;
    else if (same(path,buttons[0].opacity)) v->number=targetOpacity;
    else if (same(path,sourcePath)) {
        if (noSource) return false;
        reference={source,0};
        v->type=8;
        v->object=&reference;
    }
    else if (same(path,targetPath)) {
        destination={target,targetOpacity};
        v->type=8;
        v->object=&destination;
    }
    else if (auto* c=channel(path)) v->number=*c;
    else if (same(path,replyHost.x)) v->number=-15;
    else if (same(path,replyHost.y)) v->number=1;
    else if (same(path,replyHost.artY)) v->number=plainY;
    else if (std::strstr(path,".Neutral.visible")) { v->type=2; v->boolean=plainVisible; }
    else if (std::strstr(path,".Neutral.currentFrame")) v->number=1;
    else if (std::strstr(path,".Question.x")) v->number=13;
    else if (std::strstr(path,".Question.y")) v->number=-26.5;
    else if (std::strstr(path,".Question.Holder.Button_mc.y")) v->number=artY;
    else if (std::strstr(path,".initialized")) { v->type=2; v->boolean=ready; }
    else if (std::strstr(path,".content.")) { v->type=10; v->object=const_cast<char*>(path); }
    else return false;
    return true;
}
bool set(Root*, const char* path, const Value* v, U32 mode) {
    assert(!mode && !std::strstr(path,".graphics"));
    for (int i=0; i<4; ++i) {
        if (same(path,buttons[i].rowScaleY)) scales[i]=v->number;
    }
    if (std::strstr(path,".choices.selectedIndex")) indexUsed=int(v->number);
    if (std::strstr(path,".reply.text")) {
        const std::string markup=v->asString();
        assert(markup.find("<font")==std::string::npos);
        assert(markup.find("$Controller")==std::string::npos);
    }
    if (std::strstr(path,".f3Hud.visible")) {
        if (failShow && v->boolean) return false;
        visible=v->boolean;
    }
    if (std::strstr(path,".choices.border.width")) viewport=int(v->number)+2*padX;
    if (std::strstr(path,".f3Hud.x")) panelX=v->number;
    if (std::strstr(path,".f3Hud.scaleY")) panelScale=v->number;
    if (std::strstr(path,".f3Hud.y")) panelY=v->number;
    if (std::strstr(path,".f3Hud.swatch") && v->type==8) {
        swatch=static_cast<Transform*>(v->object);
        if (emit) {
            std::printf("    hud.swatch = %s;\n", swatch==&reference ? sourcePath :
                        swatch==&sample ? samplePath : swatch==&neutral ? replyHost.colour : targetPath);
            if (swatch==&reference) std::puts("    var reference:Dynamic=hud.swatch;");
        }
        return true;
    }
    if (auto* c=channel(path)) {
        assert(v->type==5 && (swatch==&destination || swatch==&sample || swatch==&neutral));
        *c=v->number;
        if (emit) {
            const auto* name=std::strrchr(path,'.')+1;
            if (swatch==&sample || (mixed && v->number==1 && !restoring))
                std::printf("    hud.swatch.%s = %.3f;\n",name,v->number);
            else {
                const char* from=restoring ? "hud.neutralTint" :
                    emittingConfirm && swatch==&destination ? "hud.oldTransform" : "reference";
                std::printf("    hud.swatch.%s = %s.%s;\n",name,from,name);
            }
        }
        return true;
    }
    for (int i=0; i<4; ++i) {
        if (!same(path,buttons[i].textColour) && !same(path,buttons[i].rowColour) &&
            !same(path,paths.bracketColour)) continue;
        assert(v->type==8 && v->object==&sample && same(path,samplePath) && sample.alpha==1);
        if (same(path,paths.bracketColour)) frameTint=sample.rgb;
        else if (same(path,buttons[i].rowColour)) { entries[i]=sample.rgb; ++entryWrites; }
        else { rows[i]=sample.rgb; ++rowWrites; }
        if (emit) std::printf("    %s = hud.swatch;\n",path);
        return true;
    }
    if (same(path,replyHost.colour)) {
        assert(v->type==8 && v->object==&neutral && neutral.alpha==heldOpacity);
        if (emit) std::printf("    %s = hud.swatch;\n",path);
        wheelColours[1]=neutral.rgb;
        return true;
    }
    if (same(path,targetPath)) {
        assert(v->type==8 && v->object==&destination && destination.alpha==targetOpacity);
        if (rejectColour) return false;
        if (emit) std::printf("    %s = hud.swatch;\n",targetPath);
        target=destination.rgb;
        ++colourWrites;
        return true;
    }
    if (same(path,buttons[1].opacity)) { wheelVisible=v->number==1; heldOpacity=v->number; ++opacityWrites; }
    if (same(path,buttons[0].opacity)) {
        targetLive=v->number>0;
        targetOpacity=v->number;
        ++opacityWrites;
    }
    if (same(path,buttons[0].children)) children=v->boolean;
    if (std::strstr(path,".Neutral.bUseShadedBackground")) unshaded=!v->boolean;
    if (std::strstr(path,".Neutral.visible")) plainVisible=v->boolean;
    if (std::strstr(path,".f3Hud.bShowBrackets")) framed=v->boolean;
    if (same(path,replyHost.artY)) plainY=v->number;
    if (same(path,replyHost.scaleY)) plainScale=v->number;
    if (std::strstr(path,".Question.bUseShadedBackground")) shaded=v->boolean;
    if (std::strstr(path,".Question.Holder.Button_mc.scaleX")) scaleX=v->number;
    if (std::strstr(path,".Question.Holder.Button_mc.scaleY")) scaleY=v->number;
    if (std::strstr(path,".Question.Holder.Button_mc.y")) artY=v->number;
    if (!emit) return true;
    std::printf("    %s = ",path);
    switch (v->type) {
        case 1: std::puts("null;"); break;
        case 2: std::puts(v->boolean?"true;":"false;"); break;
        case 5:
            // Emit the measured movie values in place of the mock's 176-unit page and button offset.
            if (emittingConfirm && std::strstr(path,".f3Hud.x"))
                std::puts("-width/2-root.Menu_mc.FadeHolder_mc.Neutral.x;");
            else if (emittingConfirm && std::strstr(path,".f3Hud.y"))
                std::puts("top-root.Menu_mc.FadeHolder_mc.Neutral.y;");
            else if (same(path,replyHost.artY))
                std::puts(restoring ? "hud.neutralY;" : "hud.y+7+height/2;");
            else if (sizing && same(path,paths.listBorderX))
                std::printf("(width-%d)*0.005-%.2f;\n",2*padX,rowOrigin);
            else if (sizing) std::printf("width%+.3f;\n",v->number-maxWidth);
            else if (std::strstr(path,".f3Hud.x"))
                std::puts("-width/2-root.Menu_mc.FadeHolder_mc.Question.x;");
            else if (std::strstr(path,".f3Hud.y"))
                std::printf("%.3f-height-root.Menu_mc.FadeHolder_mc.Question.y;\n",v->number+176-26.5);
            else if (std::strstr(path,".Question.Holder.Button_mc.y"))
                std::puts(emittingConfirm ? "hud.oldY;" : "hud.y+7+height/2;");
            else if (std::strstr(path,".choices.border.height") || std::strstr(path,".ScrollDown.y"))
                std::printf("height%+.3f;\n",v->number-176);
            else std::printf("%.3f;\n",v->number);
            break;
        case 6: std::printf("\"%s\";\n",v->asString()); break;
        case 10: {
            auto* value=static_cast<const char*>(v->object);
            if (same(value,"Shared.AS3.BSUIComponent"))
                std::puts("untyped __new__(root.loaderInfo.applicationDomain.getDefinition(\"Shared.AS3.BSUIComponent\"));");
            else if (std::strstr(value,"flash.")) std::printf("new %s();\n",value);
            else if (same(value,"clip")) std::printf("hud.choices.GetClipByIndex(%d);\n",row);
            else std::printf("%s;\n",value);
            if (same(value,"Shared.AS3.BSUIComponent")) std::puts("    var hud:Dynamic=root.Menu_mc.FadeHolder_mc.f3Hud;");
            break;
        }
        default: assert(false);
    }
    return true;
}
bool invoke(Root*, const char* path, Value* result, const Value* args, U32 n) {
    assert(!std::strstr(path,".graphics"));
    if (std::strstr(path,".getBounds")) {
        assert(same(path,buttons[choice].rowBounds) && args->objectOf(10) && n==1);
        result->type=8;
        result->object=&chosenBounds;
    } else if (std::strstr(path,"addEventListener")) {
        auto* handler = static_cast<Listener*>(args[1].object);
        if (same(args[0].asString(),"enterFrame")) ticker=handler;
        else if (same(args[0].asString(),"BSScrollingList::playFocusSound")) {
            assert(n==2 && same(path,paths.listAddEventListener));
            if (rejectFocus) return false;
            focus=handler;
            if (emit) std::printf("    if (focus!=null) %s(\"%s\",focus);\n",path,args[0].asString());
        } else {
            assert(n==4 && same(args[0].asString(),"BSScrollingList::itemPress") && args[3].integer>0);
            pick=handler;
            if (emit) std::printf("    %s(\"%s\",press,false,%d);\n",path,args[0].asString(),args[3].integer);
        }
    } else if (std::strstr(path,".load")) {
        assert(n==2 && args[1].type==8);
        const bool loot=same(path,paths.loadLoot);
        if (loot) ++lootLoads;
        else ++loads;
        if (emit) std::printf("    %s(new flash.net.URLRequest(\"%s\"),new flash.system.LoaderContext(false,new flash.system.ApplicationDomain(root.loaderInfo.applicationDomain)));\n", path,loot ? "HUDMenu.swf" : "Workshop_CaravanMenu.swf");
    } else if (std::strstr(path,".f3Hud.getChildAt")) {
        assert(framed && !noFrame && n==1 && args->type==3 && args->integer==1);
        result->type=10;
        result->object=const_cast<char*>("hud.getChildAt(1)");
    } else if (std::strstr(path,".GetClipByIndex")) {
        row=args->integer;
        result->type=10;
        result->object=const_cast<char*>("clip");
    } else if (std::strstr(path,".addChild") || std::strstr(path,".removeChild")) {
        assert(n==1 && args->type==10);
        const auto* source=static_cast<const char*>(args->object);
        if (same(source,"Shared.AS3.BSUIComponent")) {
            const bool plain=std::strstr(path,".Neutral.");
            assert(plain || std::strstr(path,".Question."));
            const bool adding=std::strstr(path,".addChild");
            assert(adding!=attached);
            if (adding) {
                assert(plain ? !framed && targetOpacity==0 : framed && heldOpacity==0);
                confirming=plain;
            } else assert(plain==confirming);
            attached=adding;
        }
        if (emit) std::printf("    %s(%s);\n",path, same(source,"Shared.AS3.BSUIComponent")?"hud":source);
    } else if (std::strstr(path,".UpdateBrackets")) {
        assert(n==1 && args->type==2 && args->boolean);
        if (emit) std::printf("    %s(true);\n",path);
    } else if (std::strstr(path,".InvalidateData")) ++draws;
    else if (std::strstr(path,".stopImmediatePropagation")) ++stop;
    else if (std::strstr(path,".ProcessUserEvent")) {
        assert(n==2 && same(args[0].asString(), bindings[indexUsed].action));
        assert(args[1].boolean != down);
        down=args[1].boolean;
        if (!down) ++presses;
        result->type=2;
        result->boolean=true;
    } else assert(false);
    return true;
}
}

int main(int argc, char**) {
    void* methods[0x3a]{};
    methods[0x2c]=reinterpret_cast<void*>(stringValue);
    methods[0x2e]=reinterpret_cast<void*>(createValue);
    methods[0x30]=reinterpret_cast<void*>(makeFunction);
    methods[0x31]=reinterpret_cast<void*>(set);
    methods[0x32]=reinterpret_cast<void*>(get);
    methods[0x39]=reinterpret_cast<void*>(invoke);
    Root root{methods};
    View view{{},&root};
    Args args{nullptr,&view,nullptr,nullptr,nullptr,0};
    prepare();
    assert(same(paths.colourSource,sourcePath));
    assert(same(paths.swatchGreenMultiplier,"root.Menu_mc.FadeHolder_mc.f3Hud.swatch.greenMultiplier"));
    assert(same(paths.listShownItemsHeight,"root.Menu_mc.FadeHolder_mc.f3Hud.choices.shownItemsHeight"));
    assert(same(paths.bracketColour,"root.Menu_mc.FadeHolder_mc.f3Hud.frameClip.transform.colorTransform"));
    assert(same(listHost.shade,"root.Menu_mc.FadeHolder_mc.Question.bUseShadedBackground"));
    assert(same(replyHost.shade,"root.Menu_mc.FadeHolder_mc.Neutral.bUseShadedBackground"));
    assert(same(buttons[0].colour,targetPath) && same(replyHost.colour,"root.Menu_mc.FadeHolder_mc.Neutral.transform.colorTransform"));
    assert(same(listHost.add,"root.Menu_mc.FadeHolder_mc.Question.addChild"));
    assert(same(buttons[2].caption,"root.Menu_mc.FadeHolder_mc.Negative.Holder.Button_mc.textField_tf.text"));
    assert(same(buttons[3].textColour,"root.Menu_mc.FadeHolder_mc.f3Hud.rowPositive.textField.transform.colorTransform"));
    menuSound=play;
    emit=argc>1;
    if (emit) std::puts("class Layout { public static function init(root:Dynamic) {");
    assert(attach(&view, []{}, emit ? nullptr : record) && shaded && unshaded);
    if (emit) {
        std::puts("} public static function load(root:Dynamic) {");
        assert(wheel(root,false));
        assert(load(root));
        std::puts("} public static function bind(root:Dynamic,press:Dynamic,?focus:Dynamic) {");
        assert(bind(root,*ticker->owner));
        std::puts("} public static function resize(root:Dynamic,hud:Dynamic,width:Int) {");
        sizing=true;
        assert(resize(root,*ticker->owner,maxWidth));
        sizing=false;
        for (bool checks : {false, true}) {
            mixed=checks;
            restoring=false;
            const char* prefix=checks ? "skill_" : "";
            wheelColours[1]=checks ? yellow : source;
            wheelColours[3]=checks ? red : source;
            std::printf("} public static function %sshow(root:Dynamic,hud:Dynamic,height:Float,width:Int) {\n",prefix);
            std::printf("    hud.oldTransform = %s;\n",targetPath);
            std::puts("    hud.oldY = root.Menu_mc.FadeHolder_mc.Question.Holder.Button_mc.y;");
            assert(show(root,*ticker->owner,176));
            std::printf("} public static function %sconfirm(root:Dynamic,hud:Dynamic,width:Int) {\n",prefix);
            std::puts("    var height:Float=hud.rowNeutral.height;");
            std::puts("    hud.neutralY=root.Menu_mc.FadeHolder_mc.Neutral.Holder.Button_mc.y;");
            std::printf("    hud.neutralTint=%s;\n",replyHost.colour);
            std::puts("    var top:Float=hud.y+root.Menu_mc.FadeHolder_mc.Question.y+hud.rowNeutral.y;");
            if (!checks) wheelColours[1]=dim;
            emittingConfirm=true;
            rowHeight=176;
            assert(confirm(root,*ticker->owner,1));
            emittingConfirm=false;
            std::printf("} public static function %shide(root:Dynamic,hud:Dynamic) {\n",prefix);
            restoring=true;
            hide(root,*ticker->owner);
        }
        std::puts("} public static function reveal(root:Dynamic) {");
        plainVisible=false;
        ticker->owner->held=&buttons[0];
        keepReplyVisible(root,*ticker->owner);
        assert(plainVisible);
        std::puts("} public static function caption(s:String) {");
        std::puts("    return StringTools.htmlEscape(s);");
        std::puts("} }");
        return 0;
    }
    // A missing source or failed colour transfer must leave the list usable.
    auto& h=*ticker->owner;
    appendCaption=[](f3::Buffer& out, U32 slot, const char* visible) {
        assert(slot<4 && same(visible,lines[3-slot]));
        return literal(out,lines[3-slot]);
    };
    assert(fittedWidth(root)==800);
    lineCount=1;
    widths[1]=404.4;
    assert(fittedWidth(root)==456);
    widths[1]=175;
    assert(fittedWidth(root)==320);
    widths[1]=-1;
    assert(fittedWidth(root)==800);
    widths[1]=761;
    assert(fittedWidth(root)==800);
    lineCount=2;
    assert(dimmed(dim,source) && !dimmed(source,source) && !dimmed({0.4,0.3,0},source));
    noSource=true;
    syncColour(root,h,true);
    noSource=false;
    rejectColour=true;
    syncColour(root,h,true);
    rejectColour=false;
    assert(!h.recoloured && target==dim && !colourWrites);
    f3::Buffer escaped{};
    assert(literal(escaped,"A & B <C>") && same(escaped.bytes, "A &amp; B &lt;C&gt;"));
    auto step=[&](int n) { while (n--) ticker->methods->invoke(ticker,&args); };
    alpha=0;
    step(12);
    assert(lootLoads==loads && loads==0 && !targetLive);
    alpha=0.2;
    step(1);
    assert(lootLoads==loads && loads==1 && !visible && !wheelVisible);
    alpha=1;
    step(3);
    assert(lootLoads==loads && loads==1 && !visible);
    ready=true;
    step(3);
    assert(!visible && !pick && !draws); // The HUD can load after the workshop.
    lootReady=true;
    step(3);
    assert(pick && visible && !wheelVisible && draws==1);
    assert(targetLive && attached && children && scaleX==0 && scaleY==0 && artY==111.5);
    assert(target==source && colourWrites==1 && reference.alpha==0);
    assert(viewport==800 && loggedMask==5 && rowWrites==2);
    assert(rows[0]==dull && rows[1]==white && rows[2]==dull && rows[3]==white);
    assert(loggedColour==source.packed() && loggedBefore==dim.packed() && loggedAlpha==100);
    // Only the HUD renderer sees the slider. Flash must stay at full alpha.
    assert(targetOpacity==1 && visible && attached);
    const auto writes=opacityWrites;
    step(3000);
    assert(opacityWrites==writes && colourWrites==1 && rowWrites==2);
    // The HUD palette can change with the same four replies on screen.
    source={0.15,0.51,0.93};
    step(15);
    assert(target==source && colourWrites==2 && targetOpacity==1);
    // If the engine retints the button, remember its newer colour for the fade.
    const RGB changed{0.06,0.2,0.37};
    target=changed;
    step(15);
    assert(target==source && colourWrites==3 && draws==1);
    assert(targetLive && targetOpacity==1);
    assert(draws==1 && loads==1);
    Value e;
    e.type=8;
    Args event{nullptr,&view,nullptr,nullptr,&e,1};
    assert(focus && !focusSounds && !confirmations);
    auto hover=[&](int index) {
        indexUsed=index;
        focus->methods->invoke(focus,&event);
    };
    hover(-1);
    hover(4);
    assert(!focusSounds);
    hover(0);
    step(60);
    hover(3);
    assert(focusSounds==2 && !stop && !presses && !confirmations);
    for (int i=0; i<4; ++i) {
        indexUsed=i;
        pick->methods->invoke(pick,&event);
        assert(!down && presses==i+1 && stop==presses);
    }
    // The engine can replace the previously dim Question with a bright
    // reply while the list is still open and the parent is already bright.
    promptsChanged();
    pick->methods->invoke(pick,&event);
    hover(1);
    assert(presses==4 && stop==5 && !confirmations && focusSounds==2);
    step(1);
    assert(!visible && !targetLive && !attached && scaleX==1 && scaleY==1 && artY==0);
    assert(target==source && !h.recoloured);
    for (const auto& rgb: rows) assert(rgb==white);
    lineCount=1;
    widths[1]=105;
    wheelColours[2]=source;
    wheelColours[1]=changed;
    wheelColours[3]=changed;
    step(1);
    assert(draws==2 && visible && viewport==320 && loggedMask==10);
    assert(rows[0]==white && rows[1]==dull && rows[2]==white && rows[3]==dull);
    promptsChanged();
    widths[3]=515;
    target=dim;
    step(1);
    assert(target==dim && !h.recoloured); // preserve a newer game write
    target=source;
    step(1);
    assert(draws==3 && target==source && viewport==566 && rows[0]==white);
    assert(panelX==-viewport/2-13 && panelY==16.5);
    // A 150% zoomed row. A subtitle can start after the player clicks.
    chosenBounds={100,500,813,54};
    alpha=0.6;
    step(1);
    assert(visible && attached && !children && h.held==&buttons[1] && indexUsed==1);
    assert(confirming && !framed && plainScale==0 && scaleY==1 && wheelColours[1]==source);
    assert(viewport==566 && panelX-15==-283 && panelY+1==h.listTop+36 && panelScale==1);
    assert(scales[0]==0 && scales[1]==1 && scales[2]==0 && scales[3]==0);
    assert(targetOpacity==0 && heldOpacity==0.6 && draws==3);
    pick->methods->invoke(pick,&event);
    hover(1);
    assert(presses==4 && stop==6 && confirmations==1 && focusSounds==2);
    Occupied subtitles{};
    subtitles.add({365,530,550,58});
    hudLayout.publish(hudLayout.serial,subtitles);
    alpha=0.25;
    step(1);
    assert(panelY+1==h.listTop+36-20 && panelX-15==-283 && viewport==566);
    step(2);
    assert(panelY+1==h.listTop+36-20); // no cumulative shift
    hudLayout.publish(hudLayout.serial,{});
    step(1);
    assert(panelY+1==h.listTop+36 && h.selected.w==813 && h.selected.h==54);
    chosenBounds={};
    assert(targetOpacity==0 && heldOpacity==0.25);
    const auto stable=opacityWrites;
    step(6);
    assert(opacityWrites==stable && visible && h.held && confirmations==1);
    alpha=0;
    step(3);
    assert(!visible && !h.held && !attached && artY==0);
    assert(plainScale==1 && plainY==0 && heldOpacity==0 && wheelColours[1]==changed);
    for (double value : scales) assert(value==1);
    alpha=1;
    wrapsWhenNarrow=true;
    step(2);
    assert(visible && targetOpacity==1 && loads==1 && draws==4 && viewport==800);
    wrapsWhenNarrow=false;

    // Very long replies stay inside the space between crosshair and speaker.
    choice=0;
    rowHeight=268;
    alpha=0.8;
    step(1);
    assert(h.held==buttons && scales[0]==1 && scales[1]==0 && panelScale==1);
    assert(panelY+1==h.listTop && panelX-15==-viewport/2);
    assert(heldOpacity==0.8 && targetOpacity==0 && !framed);
    plainVisible=false;
    step(1);
    assert(plainVisible && h.keptVisible && visible && !targetLive);
    promptsChanged();
    step(1);
    assert(!visible && !h.held && panelScale==1 && !plainVisible && !h.keptVisible);
    plainVisible=true;
    alpha=1;
    step(2);
    assert(visible && children && !h.held && framed && !confirming && heldOpacity==0);
    choice=-1; // Cancel without a confirmed button.
    alpha=0.7;
    step(1);
    assert(!visible && !h.held && !attached);
    hover(0);
    assert(confirmations==2 && focusSounds==2); // ordinary close has no chosen reply
    // Exercise all four wheel positions with a pure green HUD. A shared
    // green transform would make red checks black. A chosen row must also
    // survive being reparented to a differently coloured Neutral button.
    source={0,1,0};
    for (int selected=0; selected<4; ++selected) {
        choice=selected;
        target=yellow;
        wheelColours[1]=orange;
        wheelColours[2]=red;
        wheelColours[3]={0,0.4,0};
        alpha=1;
        step(2);
        assert(h.checkMask==7 && h.dimMask==8 && target==white && frameTint==source);
        assert(entries[0]==yellow && entries[1]==orange && entries[2]==red && entries[3]==source);
        assert(rows[3]==dull && rows[0]==white && rows[1]==white && rows[2]==white);
        const int before=entryWrites;
        step(45);
        assert(entryWrites==before);
        source={0,0.2,1};
        step(15);
        assert(entryWrites==before+1 && frameTint==source && entries[3]==source);
        assert(entries[0]==yellow && entries[1]==orange && entries[2]==red);
        const RGB selectedTint=entries[selected];
        alpha=0.75;
        step(1);
        assert(confirmations==3+selected);
        assert(h.held==buttons+selected && target==yellow && wheelColours[1]==white);
        assert(entries[selected]==selectedTint && heldOpacity==0.75);
        alpha=0;
        step(1);
        assert(!h.checkMask && !h.dimMask && wheelColours[1]==orange && frameTint==white);
        for (const auto& tint:entries) assert(tint==white);
        source={0,1,0};
    }
    // A replacement HUD without the native bracket pair keeps the standard tint.
    noFrame=true;
    alpha=1;
    step(2);
    assert(visible && target==source && !h.checkMask);
    noFrame=false;
    target=source;
    for (auto& tint:wheelColours) tint=source;
    promptsChanged();
    step(2);
    assert(visible && target==source && frameTint==white && !h.checkMask && !h.dimMask);
    for (const auto& tint:entries) assert(tint==white);
    missing=true;
    promptsChanged();
    step(2);
    assert(!visible && wheelVisible && targetLive && children && !attached && scaleX==1 && scaleY==1);
    auto* old=ticker;
    ready=false;
    assert(attach(&view, []{}, nullptr) && old!=ticker);
    old->methods->invoke(old,&args);
    hover(2);
    assert(focusSounds==2 && confirmations==6);
    step(125);
    assert(lootLoads==loads && loads==2 && wheelVisible && !visible && ticker->owner->state==Handler::failed);

    // A missing HUD or an incompatible inventory row must restore every
    // original button even when the workshop list itself is ready.
    ready=true;
    lootReady=false;
    assert(attach(&view, []{}, nullptr));
    step(60);
    assert(wheelVisible && !visible && ticker->owner->state==Handler::failed);
    lootReady=noIndicator=true;
    assert(attach(&view, []{}, nullptr));
    step(4);
    assert(wheelVisible && !visible && !attached && ticker->owner->state==Handler::failed);
    noIndicator=false;

    // A failed property write after addChild must leave the original wheel usable.
    missing=false;
    ready=failShow=true;
    assert(attach(&view, []{}, nullptr));
    step(4);
    assert(lootLoads==loads && loads==5 && ticker->owner->state==Handler::failed);
    assert(!visible && wheelVisible && targetLive && children && !attached && scaleX==1 && scaleY==1);

    // A missing audio function or listener must never prevent a choice.
    failShow=false;
    for (bool unavailable : {false,true}) {
        menuSound=unavailable ? nullptr : play;
        rejectFocus=!unavailable;
        focus=nullptr;
        alpha=1;
        choice=1;
        assert(attach(&view, []{}, nullptr));
        step(4);
        assert(visible && !wheelVisible && pick && !focus);
        indexUsed=1;
        pick->methods->invoke(pick,&event);
        alpha=0.5;
        step(2);
        assert(ticker->owner->held==&buttons[1] && confirmations==7);
        alpha=0;
        step(1);
    }
    assert(presses==6 && stop==8 && focusSounds==2);
}
