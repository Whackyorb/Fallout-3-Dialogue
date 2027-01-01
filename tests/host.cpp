// Synthetic Windows host for the packaged DLL. No game, loader or save required.
#include "dialogue.h"
#include "captions.h"
#include "scaleform.h"
using namespace f3;
using U32 = uint32_t;
struct TestModel { unsigned char prefix[0x10]; const void* name; };
struct TestMenu { U32 constructed; unsigned char padding[0x44]; const void* name; U32 sentinel; };
extern "C" {
__declspec(dllimport) void* LoadLibraryA(const char*);
__declspec(dllimport) void* VirtualAlloc(void*, size_t, U32, U32);
__declspec(dllimport) void* GetProcAddress(void*, const char*);
__declspec(dllimport) void ExitProcess(U32);
void mockMenu(char*, const char*, const Info*, U32);
const Info* mockSelection(const unsigned char*, void*, void*);
const Info* mockRoll(const unsigned char*, void*, void*, U32);
const Info* mockRollA(const unsigned char*, void*, void*, U32);
extern const Info *rolled, *saved;
extern unsigned char pool[72];
TestMenu* mockDialogueBase(TestMenu*);
extern TestModel *flatScreen, *hudScreen;
extern U32 nameAssignments;
}

static unsigned char* allocate(U32 plugin, size_t bytes) {
    return plugin == 42 && bytes <= sizeof(pool) ? pool : nullptr;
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
static int test() {
    static Captions captions;
    captions.remember(1, "Did you see Émilie’s Pip-Boy?");
    if (!equal(captions.get(1,"DID YOU SEE ÉMILIE’S PIP-BOY?"),"Did you see Émilie’s Pip-Boy?")) return 40;
    if (!equal(captions.get(0,"NO."),"NO.")) return 41;
    captions.remember(1,"Hello, <Alias=Companion>.");
    if (!equal(captions.get(1,"HELLO, PIPER."),"HELLO, PIPER.")) return 42;
    captions.remember(1,"Later.");
    captions.clear();
    if (!equal(captions.get(1,"LATER."),"LATER.")) return 43;
    // Another plugin may already occupy LLD's preferred image base.
    auto preferred = reinterpret_cast<void*>(uintptr_t(0x180000000));
    VirtualAlloc(preferred, 0x10000, 0x2000, 1); // MEM_RESERVE, PAGE_NOACCESS
    auto dll = LoadLibraryA(".\\F3dialog.dll");
    if (!dll) return 1;
    if (dll == preferred) return 44;
    auto load = reinterpret_cast<bool(*)(Interface*)>(GetProcAddress(dll, "F4SEPlugin_Load"));
    auto* version = static_cast<U32*>(GetProcAddress(dll, "F4SEPlugin_Version"));
    if (!version || version[0] != 1 || version[1] != 48 || version[132] != 0x010b0f00 || !load) return 2;
    Interface api{0x790, 0, 0, 0, query, handle};
    if (load(&api)) return 3;
    api.runtime = 0x010b0f00;
    if (!load(&api)) return 4;
    if (!callback || !callback(nullptr, nullptr)) return 9;
    if (load(&api)) return 5; // a competing patch must fail closed
    // Supply the renderer selected by the base constructor. Only a default
    // flat layer may move, and only after the HUD screen is available.
    TestModel flat{{}, &flat}, hud{{}, &hud};
    TestMenu menu{0, {}, flat.name, 0x18800};
    flatScreen = &flat;
    if (mockDialogueBase(&menu) != &menu || menu.name != flat.name || nameAssignments) return 46;
    hudScreen = &hud;
    menu.name = &menu;
    if (mockDialogueBase(&menu) != &menu || menu.name != &menu || nameAssignments) return 47;
    menu.name = flat.name;
    if (mockDialogueBase(&menu) != &menu || menu.name != hud.name || nameAssignments != 1) return 48;
    if (menu.constructed != 3 || menu.sentinel != 0x18800 || flat.name != &flat || hud.name != &hud) return 49;
    if (mockDialogueBase(&menu) != &menu || menu.name != hud.name || nameAssignments != 1) return 50;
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
    info.first = nullptr;
    mockMenu(out, "Keep prompt", &info, 3);
    if (!equal(out, "Keep prompt  [Preview unavailable]")) return 45;
#ifdef F3_DIAGNOSTICS
    // Only the diagnostic DLL recovers from access violations.
    info.first = reinterpret_cast<const Response*>(uintptr_t(1));
    mockMenu(out, "Keep prompt", &info, 3);
    if (!equal(out, "Keep prompt")) return 10;
#endif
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
    return 0;
}
extern "C" void start() { ExitProcess(test()); }
