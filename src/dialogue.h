#pragma once
#include <stddef.h>
#include <stdint.h>

namespace f3 {
// Read-only projections of the PC 1.11.240 records, checked against
// CommonLibF4 RE/{T/TESTopicInfo,T/TESResponse,T/TESForm}.h.
struct Response {
    const void* localized;
    const Response* next;
    uint8_t data[8];
};

struct Info {
    uint8_t prefix[0x10];
    uint32_t formFlags;
    uint32_t id;
    uint16_t version;
    uint8_t type;
    uint8_t padding[5];
    const void* topic;
    uint8_t extra[8];
    const Info* shared;
    uint8_t conditions[12];
    uint16_t flags;
    uint16_t reset;
    const Response* first;
};
static_assert(offsetof(Info, topic) == 0x20);
static_assert(offsetof(Info, id) == 0x14 && offsetof(Info, type) == 0x1a);
static_assert(offsetof(Info, shared) == 0x30 && offsetof(Info, flags) == 0x44);
static_assert(offsetof(Info, first) == 0x48 && sizeof(Info) == 0x50);
static_assert(offsetof(Response, next) == 8 && sizeof(Response) == 0x18);

using ReadText = const char* (*)(const Response*);
enum class Result { full, random, missing, invalid, tooLong };

// Keep complete UTF-8 strings only. A truncated preview can change the meaning.
struct Buffer {
    char bytes[2048];
    size_t size;

    void clear() { size = 0; bytes[0] = 0; }
    bool append(const char* s) {
        if (!s) return false;
        while (*s) {
            if (size == sizeof(bytes) - 1) return false;
            bytes[size++] = *s++;
        }
        bytes[size] = 0;
        return true;
    }
};

inline Result resolve(const Info* info, ReadText read, Buffer& out) {
    out.clear();
    if (!info) return Result::missing;
    bool variant = false;
    // Bound both walks even if a mod creates cyclic records.
    for (unsigned depth = 0; ; ++depth) {
        if (depth == 16 || info->type != 0x4f || (info->formFlags & 0x40))
            return Result::invalid;
        // Random is a property of topic selection. This specific INFO
        // already won the roll for this prompt. Never roll again here.
        if (info->flags & 2) variant = true;
        if (!info->shared) break;
        info = info->shared;
    }
    if (!info->first) return Result::missing;
    unsigned count = 0;
    for (auto* part = info->first; part; part = part->next) {
        if (++count > 64) return Result::invalid;
        const char* s = read(part);
        if (!s) return Result::missing;
        while (*s && static_cast<unsigned char>(*s) <= ' ') ++s;
        if (!*s) return Result::missing;
        if (out.size && !out.append(" ")) return Result::tooLong;
        if (!out.append(s)) return Result::tooLong;
        while (out.size && static_cast<unsigned char>(out.bytes[out.size-1]) <= ' ')
            out.bytes[--out.size] = 0;
    }
    return variant ? Result::random : Result::full;
}

inline const char* preview(const Info* info, ReadText read, const char* prompt,
                           Buffer& out, Result& result) {
    result = resolve(info, read, out);
    if (result == Result::full || result == Result::random) return out.bytes;
    out.clear();
    if (prompt && *prompt && (!out.append(prompt) || !out.append("  "))) return prompt;
    if (!out.append("[Preview unavailable]")) return prompt;
    return out.bytes;
}
}
