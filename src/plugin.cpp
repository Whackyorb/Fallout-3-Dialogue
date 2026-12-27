// F3dialog, PC Steam 1.11.240. F4SE 0.7.9 ABI from ianpatt/f4se PluginAPI.h.
// No global constructors. Windows' system CRT supplies the SEH handler.
#include "dialogue.h"
#include "scaleform.h"

using namespace f3;
using U32 = uint32_t;
using Byte = uint8_t;
using Handle = void*;
extern "C" {
__declspec(dllimport) Byte* GetModuleHandleA(const char*);
__declspec(dllimport) U32 GetPrivateProfileSectionA(const char*, char*, U32, const char*);
__declspec(dllimport) int MultiByteToWideChar(U32, U32, const char*, int, wchar_t*, int);
__declspec(dllimport) int CompareStringOrdinal(const wchar_t*, int, const wchar_t*, int, int);
__declspec(dllimport) int VirtualProtect(void*, size_t, U32, U32*);
__declspec(dllimport) int FlushInstructionCache(Handle, const void*, size_t);
#ifdef F3_DIAGNOSTICS
__declspec(dllimport) U32 GetFileAttributesA(const char*);
__declspec(dllimport) Handle CreateFileA(const char*, U32, U32, void*, U32, U32, Handle);
__declspec(dllimport) int WriteFile(Handle, const void*, U32, U32*, void*);
__declspec(dllimport) int CloseHandle(Handle);
#endif
}

#ifdef F3_DIAGNOSTICS
#include "mcm_diagnostics.h"
#endif

namespace {
constexpr U32 runtime = 0x010b0f00;
struct PluginVersion {
    U32 version, pluginVersion;
    char name[256], author[256];
    U32 addresses, structures, supported[16], minimumF4SE, extra[2];
    Byte reserved[512];
};
static_assert(sizeof(PluginVersion) == 1116);
struct Interface {
    U32 f4se, game, editor, isEditor;
    void* (*query)(U32);
    U32 (*handle)();
};
struct Trampoline {
    U32 version;
    Byte* (*allocateBranch)(U32, size_t);
};

// Addresses are relative to the loaded EXE, never file offsets. Only this
// particular call to BSString::Set supplies text to the player's menu.
// The game has already chosen the INFO and still expands quest aliases after it.
constexpr size_t setPromptCall = 0x416976;
constexpr size_t assignString = 0x1e64f0;
constexpr size_t responseText = 0x693c30; // TESResponse::GetResponseText (2208288)
constexpr size_t selectCall = 0x41568a;
constexpr size_t currentInfo = 0x416600;  // GetCurrentTopicInfo (2196825)
constexpr size_t gfxRelease = 0x1ad6bb0;

Byte* base;
#ifdef F3_DIAGNOSTICS
bool tracing, auditOnly, diagnostic;

void logLine(const char* event, U32 slot, U32 id, const char* line) {
    if (!diagnostic) return;
    char key[] = " 0 00000000 ";
    key[1] = slot < 4 ? char('0' + slot) : '?';
    for (int n = 0; n < 8; ++n)
        key[10-n] = "0123456789ABCDEF"[(id >> (4*n)) & 15];
    Buffer row;
    row.clear();
    row.append(event);
    row.append(key);
    if (tracing && line) row.append(line);
    if (row.size > sizeof(row.bytes) - 3) row.size = sizeof(row.bytes) - 3;
    for (size_t i = 0; i < row.size; ++i)
        if (row.bytes[i] == '\r' || row.bytes[i] == '\n') row.bytes[i] = ' ';
    row.append("\r\n");
    Handle file = CreateFileA("F3dialog.log", 4, 3, nullptr, 4, 0x80, nullptr);
    if (file != (Handle)-1) {
        U32 written;
        WriteFile(file, row.bytes, U32(row.size), &written, nullptr);
        CloseHandle(file);
    }
}

#else
constexpr bool auditOnly = false;
inline void logLine(const char*, U32, U32, const char*) {}
#endif

// Keep the exception boundary around the read-only lookup alone. A mod
// can supply a missing or invalid response. Never retry the engine write.
__declspec(noinline) const char* resolveLine(const Info* info, const char* prompt,
                                             Buffer& text, Result& result, U32& id) {
    id = info ? info->id : 0;
    return preview(info, reinterpret_cast<ReadText>(base + responseText), prompt, text, result);
}

// Only the two player preview paths and the player confirmation call use
// these hooks. Store identities only. Reacquire the INFO before returning it.
constexpr size_t rollA = 0x4163e7, rollB = 0x416439, lookupForm = 0x311b80;
using Current = const Info* (*)(const Byte*, void*, void*, U32);
struct Page {
    const Byte* action;
    void *scene, *target;
    U32 pending[4], shown[4];
};
Page page;
bool enabled;
U32 busy;
struct Guard {
    bool held = !__atomic_exchange_n(&busy, 1u, __ATOMIC_ACQUIRE);
    ~Guard() { if (held) __atomic_store_n(&busy, 0u, __ATOMIC_RELEASE); }
};

Buffer captions[4];
U32 keepCase;

__declspec(noinline) void configure(ui::Options& options) {
    if (GetModuleHandleA("mcm.dll")) {
        options.padding = true;
        char section[1536];
        const U32 n = GetPrivateProfileSectionA("Main", section, sizeof section,
                                                ".\\Data\\MCM\\Settings\\F3dialog.ini");
        if (n && n < sizeof(section)-2) ui::parseSettings(options, section);
    }
    Guard lock;
    if (!lock.held) { options.iCapitalisation = 0; return; }
    if (options.iCapitalisation) for (auto& line : captions) line.clear();
    __atomic_store_n(&keepCase, U32(options.iCapitalisation), __ATOMIC_RELEASE);
}

// Never replace a changed prompt or a game-expanded alias with a stale preview.
__declspec(noinline) bool matches(const char* a, const char* b) {
    wchar_t x[512], y[512];
    const int nx = MultiByteToWideChar(65001, 8, a, -1, x, 512);
    const int ny = MultiByteToWideChar(65001, 8, b, -1, y, 512);
    return nx && ny && CompareStringOrdinal(x,nx,y,ny,1) == 2;
}

__declspec(noinline) void restoreCase(ui::Root& root, const ui::Surface& row, U32 slot) {
    Buffer local;
    {
        Guard lock;
        if (!lock.held || !captions[slot].size) return;
        local.clear();
        local.append(captions[slot].bytes);
    }
    ui::Value label;
    if (!root.get(&label, row.text)) return;
    const char* current = label.asString();
    if (!current) return;
    const char *a = current, *b = local.bytes;
    while (*a && *a == *b) { ++a; ++b; }
    if (*a == *b || !matches(current, local.bytes)) return;
    ui::Value restored;
    restored.type = 6;
    restored.object = local.bytes;
    root.set(row.text, &restored);
}

void resetPage() {
    Guard lock;
    if (lock.held) page = {};
}

void displayed(U32 slot, U32 id, Result result) {
    if (!enabled || slot >= 4) return;
    Guard lock;
    if (!lock.held) return;
    page.shown[slot] = result == Result::random && page.pending[slot] == id ? id : 0;
    page.pending[slot] = 0;
}

bool randomInfo(const Info* info) {
    return info && info->type == 0x4f && info->topic && (info->flags & 2) &&
           !(info->formFlags & 0x40);
}

const Info* choose(const Byte* action, void* scene, void* target, U32 type, bool confirm) {
    const U32 slot = confirm ? *reinterpret_cast<const U32*>(action + 0xe0) : type;
    auto* roll = reinterpret_cast<Current>(base + currentInfo)(action, scene, target, type);
    if (!enabled || slot >= 4 || (confirm && type != 4)) return roll;
    U32 id;
    {
        Guard lock;
        if (!lock.held) return roll;
        if (page.action != action || page.scene != scene || page.target != target)
            page = {action, scene, target, {}, {}};
        id = page.shown[slot];
        if (confirm) page = {};
        else page.pending[slot] = page.shown[slot] = 0;
    }
    const Info* result = roll;
    if (randomInfo(roll)) {
        if (id && id != roll->id) {
            auto* saved = reinterpret_cast<const Info* (*)(U32)>(base + lookupForm)(id);
            if (randomInfo(saved) && saved->id == id && saved->topic == roll->topic) {
                result = saved;
                logLine(confirm ? "variant-held" : "preview-held", slot, id, "");
            }
        }
        if (!confirm) {
            Guard lock;
            if (lock.held && page.action == action && page.scene == scene && page.target == target)
                page.pending[slot] = result->id;
        }
    }
    return result;
}

const Info* previewChoice(const Byte* action, void* scene, void* target, U32 slot) {
    return choose(action, scene, target, slot, false);
}

const Info* selected(const Byte* action, void* scene, void* target, U32 type) {
    [[maybe_unused]] const auto slot = action[0xe0];
    auto* info = choose(action, scene, target, type, true);
    logLine("selected", slot, info ? info->id : 0, "");
    return info;
}

void setPreview(void* target, const char* prompt, const Info* info, U32 slot) {
    Buffer text;
    Result result = Result::invalid;
    U32 id = 0;
    const char* line = prompt;
    logLine("prompt-start", slot, 0, "");
    __try {
        line = resolveLine(info, prompt, text, result, id);
    } __except (__exception_code() == 0xc0000005 ? 1 : 0) {
        logLine("unreadable-response", slot, 0, "");
        line = prompt;
        id = 0;
        result = Result::invalid;
    }
    logLine(result == Result::full ? "preview" :
            result == Result::random ? "variant-preview" : "fallback", slot, id, line);
    using Assign = void (*)(void*, const char*, size_t);
    reinterpret_cast<Assign>(base + assignString)(target, auditOnly ? prompt : line, 0);
    displayed(slot, id, result);
    if (slot < 4 && __atomic_load_n(&keepCase, __ATOMIC_ACQUIRE)) {
        Guard lock;
        if (lock.held) {
            captions[slot].clear();
            if (line == text.bytes) captions[slot].append(line);
        }
    }
    ui::promptsChanged();
    logLine("prompt-ready", slot, id, "");
}

bool decorate(ui::View* view, ui::Value*) {
#ifdef F3_DIAGNOSTICS
    const auto state = ui::attach(view, [] { resetPage(); logLine("layout-start", 4, 0, ""); },
                                  [] { logLine("rows-sized", 4, 0, ""); },
                                  [](const char* tag, U32 type) { logLine(tag, 4, type, ""); }, configure);
    if (state != ui::Attach::unrelated)
        logLine(state == ui::Attach::watching ? "panel-watching" :
                state == ui::Attach::panel ? "panel-ready" :
                state == ui::Attach::arranged ? "layout-ready" : "original-menu", 4, 0, "");
#else
    ui::attach(view, resetPage, nullptr, nullptr, configure);
#endif
    return true;
}

template<size_t N>
bool matches(size_t address, const char (&expected)[N]) {
    for (size_t i = 0; i < N - 1; ++i)
        if (base[address+i] != Byte(expected[i])) return false;
    return true;
}

bool compatible() {
    // Check the register context, call targets and response accessor before
    // changing anything. Reject other builds and conflicting menu hooks.
    return matches(setPromptCall-8, "\x45\x33\xc0\x48\x8d\x4c\x24\x20"
                  "\xe8\x75\xfb\xdc\xff\x48\x8b\xcf") &&
           matches(0x416913, "\x48\x8b\xf9") &&
           matches(0x41690f, "\x44\x0f\xb6\xfa") &&
           matches(assignString, "\x40\x57\x41\x54\x41\x55\x41\x56\x41\x57") &&
           matches(responseText, "\xe9\xcb\xe4\xcb\xff") &&
           matches(lookupForm, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x8b\xf9") &&
           matches(rollA-6, "\x49\x8b\xd7\x49\x8b\xcd\xe8\x14\x02\x00\x00") &&
           matches(rollB-6, "\x49\x8b\xcd\x44\x8b\xcb\xe8\xc2\x01\x00\x00") &&
           matches(selectCall-6, "\x49\x8b\xd5\x49\x8b\xcf\xe8\x71\x0f\x00\x00");
}

struct Call {
    Byte* site;
    int32_t delta;

    bool prepare(Byte* bridge, uintptr_t handler, bool prompt) {
        const auto distance = intptr_t(bridge) - intptr_t(site + 5);
        if (distance < INT32_MIN || distance > INT32_MAX) return false;
        delta = int32_t(distance);
        // F4SE's near branch pool. Preserve the two original string arguments.
        // RDI = player INFO, R15B = original slot. Pass them as args 3 and 4.
        if (prompt) {
            for (Byte b : passChoice) *bridge++ = b;
        }
        for (Byte b : indirectJump) *bridge++ = b;
        for (int i = 0; i < 8; ++i) *bridge++ = Byte(handler >> (8*i));
        return true;
    }

    bool install() const {
        U32 old;
        if (!VirtualProtect(site, 5, 0x40, &old)) return false;
        // Existing opcode is CALL rel32. Only replace the displacement.
        for (int i = 0; i < 4; ++i) site[1+i] = Byte(U32(delta) >> (8*i));
        VirtualProtect(site, 5, old, &old);
        FlushInstructionCache((Handle)-1, site, 5);
        return true;
    }
    static constexpr Byte passChoice[] = {0x49,0x89,0xf8, 0x45,0x0f,0xb6,0xcf};
    static constexpr Byte indirectJump[] = {0xff,0x25,0,0,0,0};
};
}

extern "C" {
__declspec(dllexport) PluginVersion F4SEPlugin_Version = {
    1, 19, "F3dialog", "F3dialog", 0, 0, {runtime}, 0x790, {}, {}
};

__declspec(dllexport) bool F4SEPlugin_Load(const Interface* api) {
    if (!api || api->isEditor || api->game != runtime || !api->query || !api->handle) return false;
    base = GetModuleHandleA(nullptr);
#ifdef F3_DIAGNOSTICS
    auditOnly = GetFileAttributesA("Data\\F4SE\\Plugins\\F3dialog.audit") != UINT32_MAX;
    tracing = auditOnly || GetFileAttributesA("Data\\F4SE\\Plugins\\F3dialog.trace") != UINT32_MAX;
    diagnostic = tracing || GetFileAttributesA("Data\\F4SE\\Plugins\\F3dialog.debug") != UINT32_MAX;
#endif
    if (!base || !compatible()) return false;
    ui::restoreCase = restoreCase;
    // Steam 1.11.240 getter for bDialogueSubtitles:Interface. Read the
    // live preference so profile overrides and in-game toggles take effect.
    if (matches(0x107e470, "\x0f\xb6\x05\xc9\xcd\xeb\x01\xc3"))
        ui::dialogueSubtitles = base + 0x2f3b240;
    auto* pool = static_cast<Trampoline*>(api->query(7));
    if (!pool || !pool->version || !pool->allocateBranch) return false;
    const size_t size = 56;
    Byte* buffer = pool->allocateBranch(api->handle(), size);
    if (!buffer) return false;
    Call menu{base+setPromptCall, 0}, choice{base+selectCall, 0};
    if (!menu.prepare(buffer, uintptr_t(&setPreview), true)) return false;
    Call a{base+rollA, 0}, b{base+rollB, 0};
    if (!a.prepare(buffer+40, uintptr_t(&previewChoice), false) ||
        !b.prepare(buffer+40, uintptr_t(&previewChoice), false) ||
        !choice.prepare(buffer+24, uintptr_t(&selected), false)) return false;
    FlushInstructionCache((Handle)-1, buffer, size);
    if (!menu.install()) return false;
    // Never unload a plugin after installing its first callback.
    if (!choice.install()) logLine("selection-unavailable", 4, 0, "");
    else if (!auditOnly) {
        enabled = a.install() && b.install();
        if (!enabled) logLine("pinning-unavailable", 4, 0, "");
    }
    if (!auditOnly) {
        auto* scaleform = static_cast<ui::Scaleform*>(api->query(2));
        ui::release = reinterpret_cast<ui::Release>(base + gfxRelease);
        if (!matches(gfxRelease, "\x8b\x42\x08\x25\x8f\x00\x00\x00\x83\xf8\x06") ||
            !scaleform || !scaleform->version || !scaleform->registerPlugin ||
            !scaleform->registerPlugin("F3dialog", decorate))
            logLine("original-menu", 4, 0, "");
    }
#ifdef F3_DIAGNOSTICS
    mcm_debug::start(base);
#endif
    logLine(auditOnly ? "audit" : "active-0.3.0", 4, 0, "");
    return true;
}

int DllMain(Handle, U32, void*) { return 1; }
}
