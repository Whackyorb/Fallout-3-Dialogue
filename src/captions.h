#pragma once
#include "dialogue.h"

extern "C" {
__declspec(dllimport) int MultiByteToWideChar(uint32_t, uint32_t, const char*, int, wchar_t*, int);
__declspec(dllimport) int CompareStringOrdinal(const wchar_t*, int, const wchar_t*, int, int);
}

namespace f3 {
// DialogueMenu uppercases the line before it reaches either button property.
// Only use the original when it still matches the game's expanded caption.
// The caller holds the page lock while accessing the strings and scratch space.
struct Captions {
    Buffer slots[4];
    static constexpr int capacity = sizeof(Buffer::bytes);
    wchar_t source[capacity], rendered[capacity];

    void clear() {
        for (auto& line : slots) line.clear();
    }
    void remember(uint32_t slot, const char* line) {
        if (slot >= 4) return;
        slots[slot].clear();
        if (line && !slots[slot].append(line)) slots[slot].clear();
    }
    const char* get(uint32_t slot, const char* visible) {
        if (slot >= 4 || !slots[slot].size || !visible) return visible;
        constexpr uint32_t utf8 = 65001, strict = 8;
        const int a = MultiByteToWideChar(utf8, strict, slots[slot].bytes, -1, source, capacity);
        const int b = MultiByteToWideChar(utf8, strict, visible, -1, rendered, capacity);
        if (a && a == b && CompareStringOrdinal(source, a-1, rendered, b-1, 1) == 2)
            return slots[slot].bytes;
        return visible;
    }
};
}
