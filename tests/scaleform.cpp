#include "scaleform.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <string>

using namespace f3::ui;
namespace {
constexpr size_t count = std::size(layout);
size_t reads, writes, failGet, failSet, wrongType;
std::map<std::string, int> state;

bool get(Root*, Value* value, const char* path) {
    if (reads == count) return false;
    const auto i = reads++;
    assert(writes == 0 && i < count && std::strcmp(layout[i].path, path) == 0);
    if (i == failGet) return false;
    if (i != wrongType) {
        value->type = layout[i].flag ? 2 : 3;
        value->integer = state.at(path);
    }
    return true;
}
bool set(Root*, const char* path, const Value* value, U32 mode) {
    assert(reads == count && mode == 0);
    if (writes++ == failSet) return false;
    assert(value->type == 2 || value->type == 3 || value->type == 5);
    state.at(path) = value->type == 5 ? int(value->number * 100 + (value->number < 0 ? -0.5 : 0.5)) : value->type == 2 ? int(value->boolean) : value->integer;
    return true;
}
}

static bool customSet(Root*, const char* path, const Value* v, U32) {
    std::printf("    %s = ", path);
    if (v->type == 2) std::puts(v->boolean ? "true;" : "false;");
    else if (v->type == 5) std::printf("%.5f;\n", v->number);
    else std::printf("%d;\n", v->integer);
    return true;
}
static bool emit;
static size_t calls;
static int fillColors[3];
static bool draw(Root*, const char* path, Value*, const Value* args, U32 n) {
    assert(std::strstr(path, ".Holder.graphics."));
    if (!std::strstr(path, ".clear")) assert(n == (calls%3 == 0 ? 1u : calls%3 == 1 ? 4u : 0u));
    if (n == 1) fillColors[(calls/3)%3] = args[0].integer;
    if (n || !std::strstr(path, ".clear")) ++calls;
    if (emit) std::printf("    %s(", path);
    for (U32 i = 0; i < n; ++i) {
        assert(args[i].type == 3);
        if (emit) std::printf("%s%d", i ? "," : "", args[i].integer);
    }
    if (emit) std::puts(");");
    return true;
}

// Replay dimensions measured from the installed movie by the Ruffle fixture.
static std::map<std::string,double> metrics;
static bool measure(Root*, Value* value, const char* path) {
    value->type = 5;
    value->number = metrics.at(path);
    return true;
}
static bool moveRow(Root*, const char* path, const Value* value, U32) {
    assert(value->type == 5);
    if (emit) std::printf("    %s = %.3f;\n",path,value->number);
    ++writes;
    return true;
}
static void sample(Root& root, const char* name, bool pad, double height, int pitch) {
    constexpr int keyboard[] = {23,15,19,16}, controller[] = {19,17,17,17};
    for (int i = 0; i < 4; ++i) {
        const auto& row = surfaces[i];
        int width = pad ? controller[i] : keyboard[i];
        metrics[row.textHeight] = i == 1 ? height : 30.45;
        metrics[row.textX] = i < 2 ? -900-width : width;
        metrics[row.iconWidth] = width;
        metrics[row.iconHeight] = 33.2;
        metrics[row.holderX] = i < 2 ? -width : 0;
        metrics[row.holderY] = 3.5;
    }
    if (emit) std::printf("} public static function %s(root:Dynamic) {\n",name);
    Geometry prev{};
    assert(reflow(root,prev));
    assert(prev.rows[0].y == 144 - 3*34 - pitch);
    assert(prev.rows[3].y == 110);
    auto oldWrites = writes, oldCalls = calls;
    assert(reflow(root,prev) && writes == oldWrites && calls == oldCalls);
}

int main(int argc, char** argv) {
    void* methods[0x3a]{};
    methods[0x32] = reinterpret_cast<void*>(get);
    methods[0x31] = reinterpret_cast<void*>(set);
    Root root{methods};
    View view{{}, &root};
    assert(attach(nullptr) == Attach::unrelated);
    for (const auto& entry : layout) state.emplace(entry.path, entry.flag ? 0 : 17);
    assert(state.size() == count);
    const auto initial = state;
    for (size_t i = 0; i < count; ++i) {
        failGet = i;
        failSet = wrongType = count;
        reads = writes = 0;
        assert(attach(&view) == (i ? Attach::original : Attach::unrelated));
        assert(!writes && state == initial);
        failGet = count;
        wrongType = i;
        reads = 0;
        assert(attach(&view) == (i ? Attach::original : Attach::unrelated));
        assert(!writes && state == initial);
        failSet = i;
        wrongType = count;
        reads = 0;
        assert(attach(&view) == Attach::original);
        assert(writes == i*2 + 1 && state == initial);
    }
    reads = writes = 0;
    failSet = count;
    assert(attach(&view) == Attach::arranged);
    assert(writes == count);
    for (const auto& entry : layout) assert(state.at(entry.path) == entry.value);

    // Generate the test fixture from precisely the properties the DLL wrote.
    methods[0x39] = reinterpret_cast<void*>(draw);
    emit = argc == 2 && std::strcmp(argv[1], "--fixture") == 0;
    if (emit) {
        std::printf("class Layout { public static inline var renderPriority = %d;\n", renderPriority);
        std::puts("public static function apply(root:Dynamic) {");
        for (const auto& entry : layout) {
            std::printf("    %s = ", entry.path);
            if (entry.flag) std::puts(state.at(entry.path) ? "true;" : "false;");
            else if (entry.percent) std::printf("%.2f;\n", state.at(entry.path)/100.0);
            else std::printf("%d;\n", state.at(entry.path));
        }
    }
    reads = writes = 0;
    assert(attach(&view) == Attach::panel && calls == 36);
    methods[0x32] = reinterpret_cast<void*>(measure);
    methods[0x31] = reinterpret_cast<void*>(moveRow);
    sample(root, "mixed", false, 54.9, 56);
    sample(root, "compact", false, 30.45, 34);
    sample(root, "pad", true, 54.9, 56);
    sample(root, "three", false, 79.35, 78);
    if (emit) {
        std::puts("} public static function custom(root:Dynamic) {");
        methods[0x32] = reinterpret_cast<void*>(get);
        methods[0x31] = reinterpret_cast<void*>(customSet);
        reads = writes = 0;
        assert(attach(&view, nullptr, nullptr, nullptr, [](Options& o) {
            o.iFontSize = 105;
            o.padding = true;
            o.iLeft = 10;
            o.iRight = 20;
            o.iSpacing = 10;
            o.bIcons = 0;
            o.sBackground = 0x112233;
        }) == Attach::panel);
        methods[0x32] = reinterpret_cast<void*>(measure);
        methods[0x31] = reinterpret_cast<void*>(moveRow);
        std::puts("} }");
    }
    // Live PC arrow icons measure about 26 local units. Check the static
    // fallback as well as the frame-adjusted layout against both origins.
    emit = false;
    for (const auto& s : surfaces) {
        const bool right = s.left == -980;
        const int label = right ? -926 : 26;
        const int holder = right ? -26 : 0;
        const int button = state.at(s.buttonX);
        assert(button + label == s.left + 60);
        assert(button + holder + state.at(s.iconX)/100.0 + 13 == s.left + 22.5);
        metrics[s.textX] = label;
        metrics[s.holderX] = holder;
        metrics[s.iconWidth] = 26;
        metrics[s.textHeight] = 30.45;
    }
    Geometry arrows{};
    assert(reflow(root, arrows));
    assert(arrows.rows[0].y == 8);
    for (int i = 0; i < 4; ++i) {
        const auto& s = surfaces[i];
        const auto& r = arrows.rows[i];
        assert(r.buttonX + metrics[s.textX] == s.left + 60);
        assert(r.buttonX + metrics[s.holderX] + r.iconX + 13 == s.left + 22.5);
    }

    Options o;
    assert(!o.customTextColors() && !o.iCapitalisation);
    assert(o.sBackground == 0x091b0f && o.sColumn == 0x142f1e);
    o.padding = true;
    parseSettings(o, "iLeft=10\0iRight=20\0iBottom=25\0iFontSize=125\0iSpacing=10\0"
                     "bIcons=0\0iOpacity=0\0iMenuOpacity=15\0iCapitalisation=2\0sText=-1,1,2\0sHighlight=#1x\0"
                     "bCustomColors=0\0sBackground=12, 34, 56\0sColumn=#ab03FE\0");
    assert(!o.iCapitalisation && !o.customTextColors());
    assert(o.sBackground == 0x0c2238 && o.sColumn == 0xab03fe);
    assert(configured(6, o).value == 0x0c2238);
    parseSettings(o, "sText=256,0,0\0sText=#1234567\0sText=1,2\0sText=1,2,3,4\0iLeft=95\0");
    assert(o.sText == 0xffffff && o.iLeft == 10);
    assert(o.width() == 796 && configured(5,o).value == 761 && configured(7,o).value);
    assert(o.origin(-980) == 128 - 640 + 980*1.125);
    assert(o.bottom() == 72);
    calls = 0;
    Geometry custom{};
    assert(reflow(root, custom, o) && calls == 24);
    assert(custom.rows[3].y == 72-43-10);
    for (int i = 0; i < 4; ++i)
        assert(custom.rows[i].buttonX + metrics[surfaces[i].textX] == surfaces[i].left+15);
    o.bIcons = 1;
    calls = 0;
    assert(paintRow(root, surfaces[0], 50, o) && calls == 9);
    assert(fillColors[0] == 0x0c2238 && fillColors[1] == 0xab03fe && fillColors[2] == 0x80bf8e);
    parseSettings(o, "sHighlight=#FFD764\0");
    assert(o.customTextColors() && o.color(true) == 0xffd764 && o.color(false) == 0xffffff);
    parseSettings(o, "sHighlight=255,255,255\0");
    assert(!o.customTextColors());
    parseSettings(o, "sText=10,20,30\0");
    assert(o.customTextColors() && o.color(false) == 0x0a141e && o.color(true) == 0xffffff);
    parseSettings(o, "sText=#ffffff\0");
    assert(!o.customTextColors());
}
