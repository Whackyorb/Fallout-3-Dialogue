// Diagnostic build only. Observe first-chance faults without handling them.
// The game and other plugins can recover from some of these events.
#pragma once
namespace mcm_debug {
struct ExceptionRecord {
    U32 code, flags;
    void* nested;
    void* address;
    U32 count, padding;
    uintptr_t info[15];
};
struct ExceptionPointers { const ExceptionRecord* record; void* context; };
struct Region {
    void* start;
    void* allocation;
    U32 protection, padding;
    size_t size;
    U32 state, access, type, reserved;
};
static_assert(offsetof(ExceptionRecord, info) == 32 && sizeof(Region) == 48);
extern "C" {
__declspec(dllimport) Handle AddVectoredExceptionHandler(U32, int (*)(ExceptionPointers*));
__declspec(dllimport) size_t VirtualQuery(const void*, Region*, size_t);
__declspec(dllimport) U32 GetCurrentThreadId();
__declspec(dllimport) U32 GetTickCount();
}
Handle file;
U32 writing;
Byte* game;
Byte* plugin;
Byte* extender;
Byte* mcm;

struct Line {
    char data[320];
    U32 used = 0;
    void add(const char* s) {
        while (*s && used < sizeof(data)) data[used++] = *s++;
    }
    void hex(uintptr_t v) {
        for (int i = 60; i >= 0; i -= 4)
            data[used++] = "0123456789ABCDEF"[(v >> i) & 15];
    }
    void location(void* address) {
        Region region;
        if (!VirtualQuery(address, &region, sizeof region)) {
            hex(uintptr_t(address));
            return;
        }
        auto* base = region.allocation;
        if (base == game) add("Fallout4");
        else if (base == plugin) add("F3dialog");
        else if (base == extender) add("F4SE");
        else if (base == mcm && mcm) add("MCM");
        else hex(uintptr_t(base));
        add("+");
        hex(uintptr_t(address) - uintptr_t(base));
    }
    void write() {
        add("\r\n");
        U32 written;
        WriteFile(file, data, used, &written, nullptr);
    }
};

int observe(ExceptionPointers* p) {
    const auto& event = *p->record;
    if (event.code != 0xc0000005 && event.code != 0xc000001d &&
        event.code != 0xc0000094 && event.code != 0xc0000006) return 0;
    if (__atomic_exchange_n(&writing, 1u, __ATOMIC_ACQUIRE)) return 0;
    Line row;
    row.add("first-chance tick="); row.hex(GetTickCount());
    row.add(" thread="); row.hex(GetCurrentThreadId());
    row.add(" code="); row.hex(event.code);
    row.add(" at="); row.location(event.address);
    if ((event.code == 0xc0000005 || event.code == 0xc0000006) && event.count >= 2) {
        row.add(event.info[0] == 0 ? " read=" : event.info[0] == 1 ? " write=" : " execute=");
        row.hex(event.info[1]);
    }
    row.write();
    __atomic_store_n(&writing, 0u, __ATOMIC_RELEASE);
    return 0; // EXCEPTION_CONTINUE_SEARCH
}

void start(Byte* base) {
    if (file || GetFileAttributesA("Data\\F4SE\\Plugins\\F3dialog.mcmdebug") == UINT32_MAX) return;
    file = CreateFileA("F3dialog-MCM.log", 4, 3, nullptr, 4, 0x80, nullptr);
    if (file == (Handle)-1) return;
    game = base;
    plugin = GetModuleHandleA("F3dialog.dll");
    extender = GetModuleHandleA("f4se_1_11_240.dll");
    mcm = GetModuleHandleA("mcm.dll");
    Line row;
    row.add("MCM diagnostic 0.3.0-diag tick=");
    row.hex(GetTickCount());
    row.add(AddVectoredExceptionHandler(1, observe) ? " observer ready" : " observer unavailable");
    row.write();
}
}
