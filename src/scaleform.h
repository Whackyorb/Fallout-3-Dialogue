#pragma once
#include <stddef.h>
#include <stdint.h>

// F4SE ScaleformMovie.h and ScaleformValue.h, Steam 1.11.240.
// Use the existing dialogue controls and their own drawing surfaces.
// No movie loading, display object creation, or retained movie pointers.
namespace f3::ui {
using U32 = uint32_t;
struct Value;
struct Root {
    void** methods;
    bool get(Value* result, const char* path) {
        using Get = bool (*)(Root*, Value*, const char*);
        return reinterpret_cast<Get>(methods[0x32])(this, result, path);
    }
    bool draw(const char* path, Value* result, const Value* args, U32 count) {
        using Invoke = bool (*)(Root*, const char*, Value*, const Value*, U32);
        return methods[0x39] && reinterpret_cast<Invoke>(methods[0x39])(this, path, result, args, count);
    }
    bool set(const char* path, const Value* value) {
        using Set = bool (*)(Root*, const char*, const Value*, U32);
        return reinterpret_cast<Set>(methods[0x31])(this, path, value, 0);
    }
};
struct View {
    uint8_t reserved[0x18];
    Root* root;
};
struct Scaleform {
    U32 version;
    bool (*registerPlugin)(const char*, bool (*)(View*, Value*));
};
using Release = void (*)(void*, Value*, void*);
inline Release release;

struct Value {
    void* api = nullptr;
    U32 type = 0;
    union {
        void* object = nullptr;
        int32_t integer;
        double number;
        bool boolean;
    };
    void* extra = nullptr;
    Value() = default;
    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;
    ~Value() {
        if ((type & 0x40) && api) release(api, this, object);
    }
    bool compatible(bool flag) const {
        return flag ? type == 2 : type >= 3 && type <= 5;
    }
};
static_assert(sizeof(Value) == 0x20 && offsetof(Value, object) == 0x10);
static_assert(offsetof(View, root) == 0x18);

struct Change {
    const char* path;
    int32_t value;
    bool flag = false;
    bool percent = false;
};

// Coordinates are relative to the stock FadeHolder, which the game moves
// with its safe area. The top two labels extend LEFT from their original
// icon, so move the icon artwork to the beginning of the wrapped label.
#define F3_BASE(slot) "root.Menu_mc.FadeHolder_mc." #slot
#define F3_BUTTON(slot) F3_BASE(slot) ".Holder.Button_mc."
#define F3_TEXT(slot) F3_BUTTON(slot) "textField_tf."
#define F3_ROW(slot, x, y) \
    {F3_BASE(slot) ".x", x}, {F3_BASE(slot) ".y", y}, \
    {F3_BASE(slot) ".scaleX", 90, false, true}, {F3_BASE(slot) ".scaleY", 90, false, true}, \
    {F3_TEXT(slot) "wordWrap", 1, true}, {F3_TEXT(slot) "width", 900}, \
    {F3_TEXT(slot) "backgroundColor", 0x091b0f}, {F3_TEXT(slot) "background", 1, true}
inline constexpr Change layout[] = {
    F3_ROW(Positive, -423, 92),
    F3_ROW(Negative, -423, 40),
    F3_ROW(Neutral, 423, -12),
    F3_ROW(Question, 423, -64),
    // The arrow font is ~26 units wide in the PC menu. Compensate for
    // opposite justification even before receiving the first frame.
    {F3_BUTTON(Positive) "x", -6}, {F3_BUTTON(Negative) "x", -6},
    {F3_BUTTON(Neutral) "x", 6}, {F3_BUTTON(Question) "x", 6},
    {F3_BUTTON(Positive) "IconHolderInstance.IconAnimInstance.x", -2450, false, true},
    {F3_BUTTON(Negative) "IconHolderInstance.IconAnimInstance.x", -2450, false, true},
    {F3_BUTTON(Neutral) "IconHolderInstance.IconAnimInstance.x", -95050, false, true},
    {F3_BUTTON(Question) "IconHolderInstance.IconAnimInstance.x", -95050, false, true},
};
// Paint on the stock holders so the panel follows their visibility and fades.
// Start with the 0.1.4 layout until the first measured frame.
// Keep the existing text backgrounds as a fallback on Flash players that
// don't expose Graphics. Never clear graphics owned by the game.
struct Surface {
    const char *begin, *rect, *end;
    int left;
    const char *clear, *rowY, *textHeight, *holderX, *holderY;
    const char *iconX, *iconY, *iconWidth, *iconHeight, *textX, *buttonX, *alpha, *pressed;
};
#define F3_ICON(slot) F3_BUTTON(slot) "IconHolderInstance.IconAnimInstance."
#define F3_SURFACE(slot, left) {F3_BASE(slot) ".Holder.graphics.beginFill", \
    F3_BASE(slot) ".Holder.graphics.drawRect", F3_BASE(slot) ".Holder.graphics.endFill", left, \
    F3_BASE(slot) ".Holder.graphics.clear", F3_BASE(slot) ".y", F3_TEXT(slot) "height", \
    F3_BUTTON(slot) "IconHolderInstance.x", F3_BUTTON(slot) "IconHolderInstance.y", \
    F3_ICON(slot) "x", F3_ICON(slot) "y", F3_ICON(slot) "width", F3_ICON(slot) "height", F3_TEXT(slot) "x", F3_BUTTON(slot) "x", \
    F3_BASE(slot) ".Holder.alpha", F3_BUTTON(slot) "bButtonPressed"}
inline constexpr Surface surfaces[] = {
    F3_SURFACE(Question, -980), F3_SURFACE(Neutral, -980),
    F3_SURFACE(Negative, -40), F3_SURFACE(Positive, -40)
};
#undef F3_ICON
#undef F3_SURFACE
#undef F3_ROW
#undef F3_TEXT
#undef F3_BUTTON
#undef F3_BASE

inline bool fill(Root& root, const Surface& target, int color, int offset, int width, int height) {
    Value args[4];
    for (auto& arg : args) arg.type = 3;
    args[0].integer = color;
    Value begin, rect, end;
    if (!root.draw(target.begin, &begin, args, 1)) return false;
    args[0].integer = target.left + offset;
    args[1].integer = 0;
    args[2].integer = width;
    args[3].integer = height;
    const bool drawn = root.draw(target.rect, &rect, args, 4);
    return root.draw(target.end, &end, nullptr, 0) && drawn;
}

inline bool paintRow(Root& root, const Surface& target, int height) {
    return fill(root, target, 0x091b0f, 0, 980, height) &&
           fill(root, target, 0x142f1e, 0, 45, height) &&
           fill(root, target, 0x80bf8e, 0, 3, height);
}

// Measure after the stock menu has formatted the localized text and chosen
// platform glyphs. Use local units for drawing and stage units for row origins.
struct Row {
    int y, height;
    double iconX, iconY, buttonX;
};
struct Geometry {
    Row rows[4];
    bool valid;
};

inline bool metric(Root& root, const char* path, double& out) {
    Value v;
    if (!root.get(&v, path) || !v.compatible(false)) return false;
    out = v.type == 5 ? v.number : double(v.integer);
    return out >= -4096 && out <= 4096;
}

inline bool position(Root& root, const char* path, double n) {
    Value v;
    v.type = 5;
    v.number = n;
    return root.set(path, &v);
}

inline bool reflow(Root& root, Geometry& previous) {
    Geometry next{};
    int bottom = 144;
    bool changed = !previous.valid;
    for (int i = 3; i >= 0; --i) {
        const auto& s = surfaces[i];
        double textHeight, iconWidth, iconHeight, holderX, holderY, textX;
        if (!metric(root, s.textX, textX) || !metric(root, s.textHeight, textHeight) || textHeight <= 0 ||
            !metric(root, s.iconWidth, iconWidth) || iconWidth <= 0 ||
            !metric(root, s.iconHeight, iconHeight) || iconHeight <= 0 ||
            !metric(root, s.holderX, holderX) || !metric(root, s.holderY, holderY)) return false;
        // Stock labels start 3.25 units below their origin at 90% scale.
        const int pitch = int((textHeight + 6.5) * 0.9 + 0.999);
        const int space = pitch < 34 ? 34 : pitch;
        bottom -= space;
        Row& r = next.rows[i];
        // Shift the entire button, including its hit area. The label and
        // icon positions are relative to it, not to the row background.
        const double buttonX = s.left + 60 - textX;
        r = {bottom, (space * 10 + 8) / 9 + 1,
             s.left + 22.5 - buttonX - holderX - iconWidth / 2,
             space / 1.8 - holderY - iconHeight / 2, buttonX};
        const Row& old = previous.rows[i];
        if (r.buttonX != old.buttonX || r.y != old.y || r.height != old.height ||
            r.iconX != old.iconX || r.iconY != old.iconY) changed = true;
    }
    if (!changed) return true;
    for (int i = 0; i < 4; ++i) {
        const auto& s = surfaces[i];
        const Row& r = next.rows[i];
        if (!position(root, s.buttonX, r.buttonX) || !position(root, s.rowY, r.y) || !position(root, s.iconX, r.iconX) ||
            !position(root, s.iconY, r.iconY)) return false;
        if (!previous.valid || previous.rows[i].height != r.height) {
            // The stock holder is an empty wrapper. Its child button owns
            // the text, icon and hit area, untouched by this graphics clear.
            Value result;
            if (!root.draw(s.clear, &result, nullptr, 0) || !paintRow(root, s, r.height)) return false;
        }
    }
    next.valid = true;
    previous = next;
    return true;
}

// F4SE ScaleformCallbacks.h: MSVC GFxFunctionHandler has two virtual slots
// and a 32-bit reference count at +8. Keep one process-lifetime reference
// as F4SE's handler cache does. Never cache the movie or any GFxValue.
struct Args { Value* result; View* movie; };
struct Handler;
struct Dispatch {
    void (*destroy)(Handler*, U32);
    void (*invoke)(Handler*, Args*);
};
using Diagnostic = void (*)(const char*, U32);
struct Handler {
    const Dispatch* methods;
    int32_t references;
    U32 padding;
    Geometry geometry;
    void (*ready)();
    Diagnostic report;
    U32 busy, revision, remaining;
    double platform;
    bool visible;
    bool masked;
    U32 opening;
};
static_assert(offsetof(Handler, references) == 8 && offsetof(Args, movie) == 8);
inline Handler* current;
inline U32 revision;
inline void promptsChanged() {
    __atomic_add_fetch(&revision, 1u, __ATOMIC_RELEASE);
}

// The game may still dispatch events to the previous movie during teardown.
// Never borrow its cached dimensions or issue recursive Scaleform calls.
struct Unlock {
    Handler* h;
    ~Unlock() { __atomic_store_n(&h->busy, 0u, __ATOMIC_RELEASE); }
};
// Alpha belongs to the game's fade and HUD settings. Never capture or
// restore an intermediate fade value. Only undo a hide we made ourselves.
inline bool panelVisibility(Root& root, bool show) {
    constexpr auto path = "root.Menu_mc.FadeHolder_mc.visible";
    if (!show) {
        Value current;
        if (!root.get(&current, path) || current.type != 2 || !current.boolean) return false;
    }
    Value value;
    value.type = 2;
    value.boolean = show;
    return root.set(path, &value);
}
inline void frame(Handler* self, Args* args) {
    if (self != __atomic_load_n(&current, __ATOMIC_ACQUIRE) ||
        __atomic_exchange_n(&self->busy, 1u, __ATOMIC_ACQUIRE)) return;
    Unlock unlock{self};
    if (!args || !args->movie || !args->movie->root) return;
    Root& root = *args->movie->root;
    // The movie reuses its old captions through the first fade-in frames.
    // Mask the common parent only while opening. Child alpha still advances.
    const U32 stamp = __atomic_load_n(&revision, __ATOMIC_ACQUIRE);
    bool complete = true, hidden = true, readable = true;
    // When settled, a single row reaching zero is enough to detect a
    // full hide. Check all four before any layout work or fade change.
    double platform = 0;
    const bool settled = self->visible && !self->remaining && !self->masked &&
                         stamp == self->revision;
    if (settled) metric(root, "root.Menu_mc.uiPlatform", platform);
    for (const auto& s : surfaces) {
        double alpha;
        if (!metric(root, s.alpha, alpha)) { readable = false; break; }
        if (&s == surfaces && settled && platform == self->platform && alpha >= 0.99) return;
        if (alpha < 0.99) complete = false;
        if (alpha > 0) hidden = false;
    }
    if (readable && hidden) {
        if (self->visible && self->report) self->report("rows-hidden", self->revision);
        self->visible = false;
        self->opening = 0;
    }
    if (readable && !self->visible && self->opening < 20) {
        if (hidden) {
            // No captions can show here. Leave the parent available for
            // stock speech challenges and other non-choice animations.
            if (self->masked && panelVisibility(root, true)) self->masked = false;
            return;
        }
        if (!self->masked) self->masked = panelVisibility(root, false);
        ++self->opening;
        // Allow one tick for stock text assignment, or up to five if the
        // game reopens without issuing any new prompts.
        if (self->opening < 20 && (!complete || self->opening == 1 ||
            (stamp == self->revision && self->opening < 5))) return;
    }
    if (self->masked && panelVisibility(root, true)) self->masked = false;
    if (!readable || !complete) {
        if (self->visible && self->report) self->report("rows-hidden", self->revision);
        if (self->visible) self->opening = 20; // leave the outgoing fade alone
        self->visible = false;
        return;
    }
    if (!settled) metric(root, "root.Menu_mc.uiPlatform", platform);
    if (!self->visible || stamp != self->revision || platform != self->platform) {
        self->visible = true;
        self->revision = stamp;
        self->platform = platform;
        self->remaining = 4; // allow stock text and icons to settle
        if (self->report) self->report("rows-visible", stamp);
    }
    if (!self->remaining) return;
    for (const auto& s : surfaces) {
        Value pressed;
        if (root.get(&pressed, s.pressed) && pressed.type == 2 && pressed.boolean) return;
    }
    bool first = !self->geometry.valid;
    if (reflow(root, self->geometry)) {
        if (first && self->ready) self->ready();
        if (!--self->remaining && self->report) self->report("rows-settled", stamp);
    } else if (!--self->remaining && self->report) {
        self->report("rows-skipped", stamp);
    }
}
inline constexpr Dispatch dispatch{[](Handler*, U32){}, frame};
// Keep an owner reference per slot. Scaleform adds a reference when it
// creates the function and releases it when the movie no longer needs it.
inline Handler handlers[8]{};

inline bool watch(Root& root, void (*ready)(), Diagnostic report) {
    using String = void (*)(Root*, Value*, const char*);
    auto string = reinterpret_cast<String>(root.methods[0x2c]);
    using Create = void (*)(Root*, Value*, Handler*, void*);
    auto create = reinterpret_cast<Create>(root.methods[0x30]);
    if (!create || !string) return false;
    __atomic_store_n(&current, static_cast<Handler*>(nullptr), __ATOMIC_RELEASE);
    for (auto& h : handlers) {
        if (__atomic_exchange_n(&h.busy, 1u, __ATOMIC_ACQUIRE)) continue;
        Unlock unlock{&h};
        if (!h.methods) {
            h.methods = &dispatch;
            h.references = 1;
        }
        if (__atomic_load_n(&h.references, __ATOMIC_ACQUIRE) != 1) continue;
        h.geometry = {};
        h.ready = ready;
        h.report = report;
        h.visible = h.masked = false;
        h.revision = __atomic_load_n(&revision, __ATOMIC_ACQUIRE);
        h.opening = 0;
        Value args[2], result;
        string(&root, &args[0], "enterFrame");
        create(&root, &args[1], &h, nullptr);
        if (report) report("listener-type", args[1].type);
        if (!args[1].object || !root.draw("root.Menu_mc.addEventListener", &result, args, 2)) {
            if (report) report("listener-failed", args[1].type);
            return false;
        }
        __atomic_store_n(&current, &h, __ATOMIC_RELEASE);
        return true;
    }
    if (report) report("listeners-busy", 0);
    return false;
}
enum class Attach { unrelated, original, arranged, panel, watching };

inline Attach attach(View* view, void (*started)() = nullptr, void (*ready)() = nullptr, Diagnostic report = nullptr) {
    if (!view || !view->root) return Attach::unrelated;
    Root& root = *view->root;
    constexpr size_t count = sizeof(layout)/sizeof(layout[0]);
    Value original[count];
    // Check every property before changing anything. Normal menu creation,
    // registration and input continue even when the tree is incompatible.
    for (size_t i = 0; i < count; ++i) {
        if (!root.get(&original[i], layout[i].path) || !original[i].compatible(layout[i].flag))
            return i ? Attach::original : Attach::unrelated;
        if (!i && started) started();
    }
    for (size_t i = 0; i < count; ++i) {
        const auto& change = layout[i];
        Value value;
        if (change.flag) {
            value.type = 2;
            value.boolean = change.value != 0;
        } else if (change.percent) {
            value.type = 5;
            value.number = change.value / 100.0;
        } else {
            value.type = 3;
            value.integer = change.value;
        }
        if (!root.set(change.path, &value)) {
            while (i) {
                --i;
                root.set(layout[i].path, &original[i]);
            }
            return Attach::original;
        }
    }
    for (const auto& s : surfaces)
        if (!paintRow(root, s, 59)) return Attach::arranged;
    return watch(root, ready, report) ? Attach::watching : Attach::panel;
}
}
