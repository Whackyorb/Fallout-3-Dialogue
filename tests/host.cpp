// Synthetic Windows host for the packaged DLL. No game, loader or save required.
#include "dialogue.h"
#include "scaleform.h"
using namespace f3;
using U32 = uint32_t;
extern "C" {
__declspec(dllimport) void* LoadLibraryA(const char*);
__declspec(dllimport) void* GetProcAddress(void*, const char*);
__declspec(dllimport) void ExitProcess(U32);
void mockMenu(char*, const char*, const Info*, U32);
const Info* mockSelection(const unsigned char*, void*, void*);
const Info* mockRoll(const unsigned char*, void*, void*, U32);
const Info* mockRollA(const unsigned char*, void*, void*, U32);
extern const Info *rolled, *saved;
extern unsigned char pool[], dialogueSubs;
}

static unsigned char* allocate(U32 plugin, size_t bytes) {
    return plugin == 42 && bytes <= 56 ? pool : nullptr;
}
static bool (*callback)(ui::View*, ui::Value*);
static bool registerMenu(const char*, decltype(callback) fn) {
    callback = fn;
    return true;
}
static void* query(U32 id) {
    static ui::Scaleform gfx{1, registerMenu};
    if (id == 2) return &gfx;
    static struct { U32 version; decltype(&allocate) branch; } tramp{1, allocate};
    return id == 7 ? &tramp : nullptr;
}
static U32 handle() { return 42; }
struct Interface {
    U32 version, runtime, editor, isEditor;
    decltype(&query) get;
    decltype(&handle) plugin;
};
static bool equal(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
static constexpr size_t changes = sizeof(ui::layout)/sizeof(ui::layout[0]);
static size_t reads, writes;
static ui::Options expected;
static bool mockGet(ui::Root*, ui::Value* output, const char* path) {
    if (reads >= changes || !equal(path, ui::layout[reads].path)) return false;
    output->type = ui::layout[reads++].flag ? 2 : 5;
    return true;
}
static bool mockSet(ui::Root*, const char* path, const ui::Value* value, U32 mode) {
    if (reads != changes || writes >= changes || mode != 0) return false;
    const auto property = ui::configured(writes, expected);
    if (!equal(path, property.path) || value->type != (property.flag ? 2u : property.percent ? 5u : 3u)) return false;
    if (property.percent) {
        if (value->number != property.value / 100.0) return false;
    } else if ((property.flag ? int(value->boolean) : value->integer) != property.value) return false;
    ++writes;
    return true;
}
static ui::Listener *listener, *redraw;
static bool rejectRender;
static double replyHeight = 30.45;
static double top;
static U32 moves;
static double fade = 1;
static int chosen = -1;
static char slow[] = "slowHideButton", fast[] = "hideButton";
static bool panel = true;
static bool down;
static U32 measurements, queries;
static double platform;
static void create(ui::Root*, ui::Value* value, ui::Listener* fn, void*) {
    ++fn->references;
    value->type = 8;
    value->object = fn;
}
static bool invoke(ui::Root*, const char* name, ui::Value*, const ui::Value* args, U32 n) {
    if (equal(name, "root.Menu_mc.addEventListener")) {
        if (n != 2 || args[0].type != 6 || !equal(static_cast<char*>(args[0].object), "enterFrame")
            || args[1].type != 8) return false;
        listener = static_cast<ui::Listener*>(args[1].object);
    } else if (equal(name, "root.stage.addEventListener")) {
        if (rejectRender || n != 4 || args[0].type != 6 || !equal(static_cast<char*>(args[0].object), "render")
            || args[1].type != 8 || args[2].type != 2 || args[2].boolean
            || args[3].type != 3 || args[3].integer >= 0) return false;
        redraw = static_cast<ui::Listener*>(args[1].object);
    }
    return true;
}
static bool hovered;
static char original[] = "Open the gate.";
static char upper[] = "OPEN THE GATE.";
static char unrelated[] = "OTHER REPLY";
static char* caption = upper;
static int restored, tint = 0xffffff;
static bool measure(ui::Root*, ui::Value* output, const char* path) {
    ++queries;
    output->type = 5;
    if (equal(path,"root.Menu_mc.uiPlatform")) { output->number = platform; return true; }
    if (equal(path,"root.Menu_mc.FadeHolder_mc.visible")) {
        output->type = 2;
        output->boolean = panel;
        return true;
    }
    for (const auto& row : ui::surfaces) {
        if (equal(path, row.over)) { output->type = 2; output->boolean = hovered; return true; }
        if (&row == &ui::surfaces[1]) {
            if (equal(path, row.text)) { output->type = 6; output->object = caption; return true; }
            if (equal(path, row.color)) { output->number = tint; return true; }
        }
        const bool selected = chosen >= 0 && &row == &ui::surfaces[chosen];
        if (equal(path, row.animation)) {
            output->type = 6;
            output->object = selected ? slow : fast;
            return true;
        }
        if (equal(path, row.alpha)) { output->number = selected ? 1 : fade; return true; }
        if (equal(path, row.pressed)) { output->type = 2; output->boolean = down; return true; }
        if (equal(path, row.textHeight)) output->number = &row == &ui::surfaces[1] ? replyHeight : 30.45;
        else if (equal(path, row.textX)) output->number = row.left == -980 ? -926 : 26;
        else if (equal(path, row.iconWidth)) output->number = 26;
        else if (equal(path, row.iconHeight)) output->number = 33.2;
        else if (equal(path, row.holderX)) output->number = row.left == -980 ? -26 : 0;
        else if (equal(path, row.holderY)) output->number = 3.5;
        else continue;
        ++measurements;
        return true;
    }
    return false;
}
static bool move(ui::Root*, const char* path, const ui::Value* value, U32) {
    if (equal(path,"root.Menu_mc.FadeHolder_mc.visible") && value->type == 2) {
        panel = value->boolean;
        return true;
    }
    if (equal(path, ui::surfaces[1].text)) {
        if (value->type != 6 || !equal(static_cast<char*>(value->object), "Open the gate.")) return false;
        caption = original;
        ++restored;
        return true;
    }
    if (value->type != 5) return false;
    if (equal(path, ui::surfaces[1].color)) tint = int(value->number);
    if (equal(path, ui::surfaces[0].rowY)) top = value->number;
    ++moves;
    return true;
}
static int test() {
    auto dll = LoadLibraryA(".\\F3dialog.dll");
    if (!dll) return 1;
    auto load = reinterpret_cast<bool(*)(Interface*)>(GetProcAddress(dll, "F4SEPlugin_Load"));
    auto* version = static_cast<U32*>(GetProcAddress(dll, "F4SEPlugin_Version"));
    if (!version || version[0] != 1 || version[1] != 19 || version[132] != 0x010b0f00 || !load) return 2;
    Interface api{0x790, 0, 0, 0, query, handle};
    if (load(&api)) return 3;
    api.runtime = 0x010b0f00;
    if (!load(&api)) return 4;
    if (!callback || !callback(nullptr, nullptr)) return 9;
    void* methods[0x3a]{};
    methods[0x2c] = reinterpret_cast<void*>(+[](ui::Root*, ui::Value* v, const char* s) {
        v->type = 6;
        v->object = const_cast<char*>(s);
    });
    methods[0x30] = reinterpret_cast<void*>(create);
    methods[0x39] = reinterpret_cast<void*>(invoke);
    methods[0x31] = reinterpret_cast<void*>(mockSet);
    methods[0x32] = reinterpret_cast<void*>(mockGet);
    ui::Root root{methods};
    ui::View view{{}, &root};
    if (!callback(&view, nullptr) || writes != changes) return 11;
    if (!listener || listener->references != 2) return 12;
    methods[0x32] = reinterpret_cast<void*>(measure);
    methods[0x31] = reinterpret_cast<void*>(move);
    ui::Args event{nullptr,&view};
    listener->methods->invoke(listener,&event);
    for (int n=0; n<4; ++n) listener->methods->invoke(listener,&event);
    if (moves != 16 || top != 8) return 13;
    listener->methods->invoke(listener,&event);
    if (moves != 16) return 14;
    replyHeight = 54.9;
    listener->methods->invoke(listener,&event);
    if (moves != 32 || top != -14) return 15;
    replyHeight = 30.45;
    listener->methods->invoke(listener,&event);
    if (moves != 48 || top != 8) return 16;
    const auto firstLayout = measurements;
    const auto priorQueries = queries;
    for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
    if (queries - priorQueries != 6000 || measurements != firstLayout) return 43;
    // Even without MCM, hide the list on confirmation with dialogue
    // subtitles enabled. A press or an ordinary fade must not hide it.
    dialogueSubs = 1;
    down = true;
    listener->methods->invoke(listener,&event);
    if (!panel) return 60;
    down = false;
    for (int i=0; i<4; ++i) {
        chosen = i;
        fade = 0.9;
        listener->methods->invoke(listener,&event);
        if (panel) return 61;
        fade = 0;
        for (int n=0; n<10; ++n) listener->methods->invoke(listener,&event);
        if (panel) return 62;
        chosen = -1;
        listener->methods->invoke(listener,&event);
        if (!panel) return 63;
        fade = 1;
        for (int n=0; n<10; ++n) listener->methods->invoke(listener,&event);
        if (!panel) return 64;
    }
    dialogueSubs = 0;
    platform = 1;
    for (int n=0; n<4; ++n) listener->methods->invoke(listener,&event);
    if (measurements == firstLayout) return 44;
    const auto settled = measurements;
    for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
    if (measurements != settled) return 17;
    fade = 0.5;
    listener->methods->invoke(listener,&event);
    fade = 0;
    for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
    fade = 1;
    down = true;
    listener->methods->invoke(listener,&event);
    if (measurements != settled || panel) return 18;
    down = false;
    listener->methods->invoke(listener,&event);
    for (int n=0; n<4; ++n) listener->methods->invoke(listener,&event);
    if (measurements == settled || !panel) return 19;
    // A branch can renew every prompt without creating a new menu.
    // Use the same short prompts for both branches to catch cached text.
    const char* branches[2][4] = {
        {"First watch", "Go back", "Across the bridge", "Which way?"},
        {"North gate", "Stay here", "Around the ridge", "Who else?"}
    };
    for (U32 branch=0; branch<2; ++branch) {
        const auto prior = measurements;
        fade = 0;
        listener->methods->invoke(listener,&event);
        if (!panel) return 40;
        fade = 1;
        listener->methods->invoke(listener,&event);
        if (panel || measurements != prior) return 41;
        for (U32 slot=0; slot<4; ++slot) {
            Response line{branches[branch][slot], nullptr, {}};
            Info choice{};
            choice.type = 0x4f;
            choice.id = 0x1000 + branch*4 + slot;
            choice.first = &line;
            char caption[64];
            mockMenu(caption, "Prompt", &choice, slot);
            if (!equal(caption, branches[branch][slot])) return 27;
        }
        for (int i=0; i<8; ++i) listener->methods->invoke(listener,&event);
        if (measurements == prior || !panel) return 28;
    }
    // A game-hidden parent must stay hidden even as the child fades finish.
    fade = 0;
    listener->methods->invoke(listener,&event);
    panel = false;
    fade = 1;
    for (int i=0; i<8; ++i) listener->methods->invoke(listener,&event);
    if (panel) return 42;
    panel = true;
    // Keep the old listener alive through a new menu's registration.
    auto* old = listener;
    reads = writes = 0;
    methods[0x32] = reinterpret_cast<void*>(mockGet);
    methods[0x31] = reinterpret_cast<void*>(mockSet);
    if (!callback(&view,nullptr) || old == listener) return 20;
    methods[0x32] = reinterpret_cast<void*>(measure);
    methods[0x31] = reinterpret_cast<void*>(move);
    auto before = measurements;
    old->methods->invoke(old,&event);
    if (measurements != before) return 21;
    --old->references;
    listener->methods->invoke(listener,&event);
    for (int n=0; n<4; ++n) listener->methods->invoke(listener,&event);
    if (measurements == before) return 22;
    // Exercise far more openings than the pool has slots. Keep the most
    // recent movie alive until its replacement has registered.
    for (int i = 0; i < 128; ++i) {
        old = listener;
        listener = nullptr;
        reads = writes = 0;
        methods[0x32] = reinterpret_cast<void*>(mockGet);
        methods[0x31] = reinterpret_cast<void*>(mockSet);
        if (!callback(&view, nullptr) || !listener || listener == old) return 23;
        methods[0x32] = reinterpret_cast<void*>(measure);
        methods[0x31] = reinterpret_cast<void*>(move);
        before = measurements;
        old->methods->invoke(old,&event);
        if (measurements != before) return 24;
        --old->references;
        fade = 0;
        listener->methods->invoke(listener,&event);
        if (measurements != before) return 25;
        fade = 1;
        listener->methods->invoke(listener,&event);
        for (int n=0; n<4; ++n) listener->methods->invoke(listener,&event);
        if (measurements == before) return 26;
    }
    if (load(&api)) return 5; // a competing patch must fail closed
    Response part2{"the gate.", nullptr, {}};
    Response part1{"Open", &part2, {}};
    Info info{};
    info.type = 0x4f;
    info.id = 0xFF10;
    info.first = &part1;
    char out[128];
    mockMenu(out, "Yes", &info, 2);
    if (!equal(out, "Open the gate.")) return 6;
    info.flags = 2;
    mockMenu(out, "Yes", &info, 1);
    if (!equal(out, "Open the gate.")) return 7;
    info.flags = 0;
    info.first = reinterpret_cast<const Response*>(uintptr_t(1));
    mockMenu(out, "Keep prompt", &info, 3);
    if (!equal(out, "Keep prompt")) return 10;
    alignas(4) unsigned char action[0xe4]{};
    rolled = &info;
    action[0xe0] = 2;
    if (mockSelection(action, &info, action) != &info) return 8;
    info.flags = 2;
    info.first = &part1;
    info.topic = action;
    Info other = info;
    other.id++;
    other.first = &part2;
    saved = &info;
    for (int check = 0; check < 8; ++check) {
        rolled = &info;
        auto* pick = mockRollA(action, &info, action, 2);
        if (pick != &info) return 29;
        mockMenu(out, "Yes", pick, 2);
        rolled = &other;
        if (check == 0) {
            for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
            pick = mockRoll(action, &info, action, 2);
            if (pick != &info) return 30;
            mockMenu(out, "Yes", pick, 2);
        }
        if (check == 1) other.topic = &other;
        if (check == 2) other.flags = 0;
        if (check == 3) action[0xe0] = 1;
        if (check == 4) saved = nullptr;
        if (check == 5) rolled = nullptr;
        if (check == 6) mockMenu(out, "No", nullptr, 2);
        auto* answer = mockSelection(action, check == 7 ? &other : &info, action);
        if (answer != (check == 0 ? &info : rolled)) return 31 + check;
        if (mockSelection(action, &info, action) != rolled) return 39;
        other.topic = action;
        other.flags = 2;
        action[0xe0] = 2;
        saved = &info;
    }
    expected.padding = true;
    // The INI was present for all standalone tests above.
    if (redraw || restored || tint != 0xffffff || !LoadLibraryA(".\\mcm.dll")) return 45;
    reads = writes = 0;
    methods[0x32] = reinterpret_cast<void*>(mockGet);
    methods[0x31] = reinterpret_cast<void*>(mockSet);
    if (!callback(&view, nullptr) || !listener->owner->options.iCapitalisation ||
        !listener->owner->options.customTextColors() || listener->owner->options.sText != 0xffb1ff) return 46;
    methods[0x32] = reinterpret_cast<void*>(measure);
    methods[0x31] = reinterpret_cast<void*>(move);
    mockMenu(out, "Yes", &info, 2);
    for (int n=0; n<8; ++n) listener->methods->invoke(listener,&event);
    if (restored != 1 || tint != 0xffb1ff || !redraw || redraw->owner != listener->owner) return 47;
    const int count = restored;
    const auto idle = queries;
    before = measurements;
    for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
    if (queries-idle != 33000 || measurements != before || restored != count) return 48;
    // The button is still mixed case at enterFrame. Its render listener
    // switches it to capitals later, before the low-priority callback.
    for (int i=0; i<4; ++i) {
        hovered = !hovered;
        listener->methods->invoke(listener,&event);
        if (restored != count+i || tint != (hovered ? 0xffd764 : 0xffb1ff)) return 49;
        caption = upper;
        redraw->methods->invoke(redraw,&event);
        if (restored != count+i+1 || caption != original) return 50;
        redraw->methods->invoke(redraw,&event);
        if (restored != count+i+1) return 51;
    }
    caption = unrelated;
    hovered = true;
    tint = 0xff0000;
    listener->methods->invoke(listener,&event);
    redraw->methods->invoke(redraw,&event);
    if (restored != count+4 || tint != 0xff0000 || caption != unrelated) return 52;
    // Original with default colours needs no hover polling once render works.
    listener->owner->options.sText = listener->owner->options.sHighlight = 0xffffff;
    const auto prior = queries;
    for (int n=0; n<3000; ++n) listener->methods->invoke(listener,&event);
    if (queries-prior != 9000 || measurements != before) return 53;
    caption = upper;
    redraw->methods->invoke(redraw,&event);
    if (caption != original || restored != count+5) return 54;
    // With dialogue subtitles off, the solitary chosen row stays visible
    // and its late uppercase redraw must still be corrected.
    fade = 0.9;
    chosen = 1;
    listener->methods->invoke(listener,&event);
    caption = upper;
    redraw->methods->invoke(redraw,&event);
    if (caption != original || !panel) return 65;
    fade = 0;
    caption = upper;
    listener->methods->invoke(listener,&event);
    if (caption != original || !panel) return 66;
    dialogueSubs = 1;
    listener->methods->invoke(listener,&event);
    if (panel) return 67;
    // A new page may replace the outgoing one without a fully hidden frame.
    chosen = -1;
    fade = 1;
    mockMenu(out, "Yes", &info, 2);
    for (int n=0; n<6; ++n) listener->methods->invoke(listener,&event);
    if (!panel) return 68;
    dialogueSubs = 0;
    // A prompt revision invalidates the previous movie's pending redraw.
    mockMenu(out, "Yes", &info, 2);
    caption = upper;
    redraw->methods->invoke(redraw,&event);
    if (caption != upper) return 55;
    // Hold only the old render listener across movie replacement. Its slot
    // must stay reserved, and its callback must ignore the new menu.
    auto* late = redraw;
    --listener->references;
    rejectRender = true;
    redraw = nullptr;
    hovered = false;
    reads = writes = 0;
    methods[0x32] = reinterpret_cast<void*>(mockGet);
    methods[0x31] = reinterpret_cast<void*>(mockSet);
    if (!callback(&view,nullptr) || redraw || late->owner == listener->owner) return 56;
    methods[0x32] = reinterpret_cast<void*>(measure);
    methods[0x31] = reinterpret_cast<void*>(move);
    mockMenu(out, "Yes", &info, 2);
    for (int n=0; n<8; ++n) listener->methods->invoke(listener,&event);
    if (caption != original) return 57;
    hovered = true;
    listener->methods->invoke(listener,&event);
    caption = upper;
    late->methods->invoke(late,&event);
    if (caption != upper) return 58;
    listener->methods->invoke(listener,&event);
    if (caption != original) return 59;
    return 0;
}
extern "C" void start() { ExitProcess(test()); }
