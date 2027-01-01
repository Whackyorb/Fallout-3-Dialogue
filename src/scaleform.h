#pragma once
#include <stddef.h>
#include <stdint.h>
#include "dialogue.h"
#include "placement.h"

// F4SE ScaleformMovie.h and ScaleformValue.h, Steam 1.11.240.
// Only access movie objects from their current Scaleform callback.
namespace f3::ui {
using U32 = uint32_t;
struct Value;
struct Root {
    void** methods;
    // Share the dispatch stubs across the many property reads and writes.
    __attribute__((noinline)) bool get(Value* result, const char* path) {
        using Get = bool (*)(Root*, Value*, const char*);
        return reinterpret_cast<Get>(methods[0x32])(this, result, path);
    }
    __attribute__((noinline)) bool invoke(const char* path, Value* result, const Value* args, U32 count) {
        using Invoke = bool (*)(Root*, const char*, Value*, const Value*, U32);
        return methods[0x39] && reinterpret_cast<Invoke>(methods[0x39])(this, path, result, args, count);
    }
    __attribute__((noinline)) bool set(const char* path, const Value* value) {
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
    __attribute__((noinline)) Value() {}
    explicit Value(bool b) : type(2), boolean(b) {}
    explicit Value(int32_t n) : type(3), integer(n) {}
    explicit Value(double n) : type(5), number(n) {}
    explicit Value(const char* s) : type(6), object(const_cast<char*>(s)) {}
    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;
    ~Value() {
        if ((type & 0x40) && api) release(api, this, object);
    }
    __attribute__((noinline)) bool objectOf(U32 kind) const { return (type & 0x8f) == kind && object; }
    const char* asString() const {
        if ((type & ~0x40u) != 6 || !object) return nullptr;
        return type & 0x40 ? *static_cast<const char**>(object) : static_cast<const char*>(object);
    }
};
static_assert(sizeof(Value) == 0x20 && offsetof(Value, object) == 0x10);
static_assert(offsetof(View, root) == 0x18);

// These display objects and their ActionScript live in the installed game.
// Only the dialogue movie owns references to them, never the DLL.
// Expand menu paths once, before F4SE registers the movie callback.
inline constexpr char holder[] = "root.Menu_mc.FadeHolder_mc.";
inline constexpr char wheelPrefix[] = "";
inline constexpr char rowPrefix[] = "f3Hud.row";
inline constexpr char hudPrefix[] = "f3Hud.";
inline constexpr char listPrefix[] = "f3Hud.choices.";
inline constexpr size_t holderLength = sizeof(holder) - 1;

#define BUTTON_PATHS(X) \
    X(alpha, wheelPrefix, ".Holder.alpha") \
    X(caption, wheelPrefix, ".Holder.Button_mc.textField_tf.text") \
    X(visible, wheelPrefix, ".visible") \
    X(currentFrame, wheelPrefix, ".currentFrame") \
    X(shade, wheelPrefix, ".bUseShadedBackground") \
    X(timeline, wheelPrefix, ".currentLabel") \
    X(opacity, wheelPrefix, ".alpha") \
    X(mouse, wheelPrefix, ".mouseEnabled") \
    X(children, wheelPrefix, ".mouseChildren") \
    X(colour, wheelPrefix, ".transform.colorTransform") \
    X(x, wheelPrefix, ".x") X(y, wheelPrefix, ".y") \
    X(artY, wheelPrefix, ".Holder.Button_mc.y") \
    X(scaleX, wheelPrefix, ".Holder.Button_mc.scaleX") \
    X(scaleY, wheelPrefix, ".Holder.Button_mc.scaleY") \
    X(add, wheelPrefix, ".addChild") X(remove, wheelPrefix, ".removeChild") \
    X(row, rowPrefix, "") \
    X(rowColour, rowPrefix, ".transform.colorTransform") \
    X(textColour, rowPrefix, ".textField.transform.colorTransform") \
    X(addPart, rowPrefix, ".addChild") \
    X(removePart, rowPrefix, ".removeChild") \
    X(border, rowPrefix, ".border") \
    X(borderX, rowPrefix, ".border.x") X(borderY, rowPrefix, ".border.y") \
    X(field, rowPrefix, ".textField") \
    X(fieldX, rowPrefix, ".textField.x") X(fieldY, rowPrefix, ".textField.y") \
    X(autoSize, rowPrefix, ".textField.autoSize") \
    X(multiline, rowPrefix, ".textField.multiline") \
    X(wrap, rowPrefix, ".textField.wordWrap") \
    X(selectable, rowPrefix, ".textField.selectable") \
    X(fieldMouse, rowPrefix, ".textField.mouseEnabled") \
    X(borderWidth, rowPrefix, ".border.width") \
    X(fieldWidth, rowPrefix, ".textField.width") \
    X(textWidth, rowPrefix, ".textField.textWidth") \
    X(lines, rowPrefix, ".textField.numLines") \
    X(rowY, rowPrefix, ".y") \
    X(rowScaleY, rowPrefix, ".scaleY") \
    X(rowBounds, rowPrefix, ".getBounds") \
    X(rowHeight, rowPrefix, ".height")

#define MENU_PATHS(X) \
    X(swatch, hudPrefix, "swatch") \
    X(swatchRedMultiplier, hudPrefix, "swatch.redMultiplier") \
    X(swatchGreenMultiplier, hudPrefix, "swatch.greenMultiplier") \
    X(swatchBlueMultiplier, hudPrefix, "swatch.blueMultiplier") \
    X(bracketColour, hudPrefix, "frameClip.transform.colorTransform") \
    X(numChildren, hudPrefix, "numChildren") \
    X(getChildAt, hudPrefix, "getChildAt") \
    X(frameClip, hudPrefix, "frameClip") \
    X(addChild, hudPrefix, "addChild") \
    X(visible, hudPrefix, "visible") \
    X(choices, hudPrefix, "choices") \
    X(bracketStyle, hudPrefix, "BracketStyle") \
    X(bracketLineWidth, hudPrefix, "bracketLineWidth") \
    X(bracketCornerLength, hudPrefix, "bracketCornerLength") \
    X(bracketPaddingX, hudPrefix, "bracketPaddingX") \
    X(bracketPaddingY, hudPrefix, "bracketPaddingY") \
    X(reply, hudPrefix, "reply") \
    X(replyText, hudPrefix, "reply.text") \
    X(bShowBrackets, hudPrefix, "bShowBrackets") \
    X(updateBrackets, hudPrefix, "UpdateBrackets") \
    X(x, hudPrefix, "x") \
    X(y, hudPrefix, "y") \
    X(colourSource, wheelPrefix, "SpeechChallengeAnim_mc.transform.colorTransform") \
    X(loader, wheelPrefix, "f3Source") \
    X(load, wheelPrefix, "f3Source.load") \
    X(lootLoader, wheelPrefix, "f3Loot") \
    X(loadLoot, wheelPrefix, "f3Loot.load") \
    X(lootReady, wheelPrefix, "f3Loot.content.CenterGroup_mc.QuickContainerWidget_mc.ListItems_mc.ItemText3.ItemName_tf") \
    X(donor, hudPrefix, "donor") \
    X(itemName, hudPrefix, "donor.ItemName_tf") \
    X(indicator, hudPrefix, "donor.SelectionIndicator_mc") \
    X(group, wheelPrefix, "f3Hud") \
    X(f3Event, wheelPrefix, "f3Event") \
    X(stopEvent, wheelPrefix, "f3Event.stopImmediatePropagation") \
    X(listBorderWidth, listPrefix, "border.width") \
    X(listX, listPrefix, "x") \
    X(listY, listPrefix, "y") \
    X(listBorderX, listPrefix, "border.x") \
    X(listBorderY, listPrefix, "border.y") \
    X(listScrollUpY, listPrefix, "ScrollUp.y") \
    X(listTextOption, listPrefix, "textOption") \
    X(clipByIndex, listPrefix, "GetClipByIndex") \
    X(listAddEventListener, listPrefix, "addEventListener") \
    X(listBorderHeight, listPrefix, "border.height") \
    X(listScrollDownY, listPrefix, "ScrollDown.y") \
    X(listSelectedIndex, listPrefix, "selectedIndex") \
    X(listEntryList, listPrefix, "entryList") \
    X(invalidate, listPrefix, "InvalidateData") \
    X(listItemsShown, listPrefix, "itemsShown") \
    X(listShownItemsHeight, listPrefix, "shownItemsHeight") \
    X(caravan, wheelPrefix, "f3Source.content.CaravanList_mc") \
    X(caravanReady, wheelPrefix, "f3Source.content.CaravanList_mc.initialized")

struct Binding { char name[sizeof("Question")], action[sizeof("MultiActivateY")]; };
inline constexpr Binding bindings[4] = {
    {"Question", "MultiActivateY"}, {"Neutral", "MultiActivateX"},
    {"Negative", "MultiActivateB"}, {"Positive", "MultiActivateA"}
};
struct Button {
#define FIELD(field, prefix, suffix) char field[holderLength + sizeof(prefix) + sizeof(Binding::name) + sizeof(suffix) - 2];
    BUTTON_PATHS(FIELD)
#undef FIELD
};
struct MenuPaths {
#define FIELD(field, prefix, suffix) char field[holderLength + sizeof(prefix) + sizeof(suffix) - 1];
    MENU_PATHS(FIELD)
#undef FIELD
};
inline Button buttons[4];
inline MenuPaths paths;
inline const Button& listHost = buttons[0];
inline const Button& replyHost = buttons[1];

// Each field is a char array. The same path list defines the storage,
// the widths to advance by and the sequence of null-terminated suffixes.
#define WIDTH(field, prefix, suffix) + sizeof(Button::field)
static_assert(sizeof(Button) == 0 BUTTON_PATHS(WIDTH));
#undef WIDTH
#define WIDTH(field, prefix, suffix) + sizeof(MenuPaths::field)
static_assert(sizeof(MenuPaths) == 0 MENU_PATHS(WIDTH));
#undef WIDTH
struct PathPart { uint8_t group, width; };
enum Group { wheelPrefixId, rowPrefixId, hudPrefixId, listPrefixId };
inline void expandPaths(void* target, const char* name, const PathPart* parts, const char* suffix) {
    static constexpr const char* prefixes[] = {wheelPrefix, rowPrefix, hudPrefix, listPrefix};
    char* next = static_cast<char*>(target);
    for (; parts->width; ++parts) {
        char* dest = next;
        next += parts->width;
        for (size_t i = 0; i < holderLength; ++i) *dest++ = holder[i];
        for (const char* p = prefixes[parts->group]; *p; ++p) *dest++ = *p;
        for (const char* p = name; *p; ++p) *dest++ = *p;
        do { *dest++ = *suffix; } while (*suffix++);
    }
}
inline void preparePaths() {
#define PART(field, prefix, suffix) {prefix##Id, sizeof(Button::field)},
    static constexpr PathPart buttonParts[] = { BUTTON_PATHS(PART) {} };
#undef PART
#define PART(field, prefix, suffix) {prefix##Id, sizeof(MenuPaths::field)},
    static constexpr PathPart menuParts[] = { MENU_PATHS(PART) {} };
#undef PART
#define SUFFIX(field, prefix, suffix) suffix "\0"
    for (int i = 0; i < 4; ++i)
        expandPaths(&buttons[i], bindings[i].name, buttonParts, BUTTON_PATHS(SUFFIX));
    expandPaths(&paths, "", menuParts, MENU_PATHS(SUFFIX));
#undef SUFFIX
}
#undef BUTTON_PATHS
#undef MENU_PATHS

inline bool number(Root& r, const char* path, double value) {
    const Value v(value);
    return r.set(path, &v);
}
inline bool flag(Root& r, const char* path, bool value) {
    const Value v(value);
    return r.set(path, &v);
}
inline bool text(Root& r, const char* path, const char* value) {
    const Value v(value);
    return r.set(path, &v);
}
inline bool readNumber(Root& r, const char* path, double& out) {
    Value v;
    if (!r.get(&v, path)) return false;
    if (v.type == 5) out = v.number;
    else if (v.type == 3 || v.type == 4) out = v.integer;
    else return false;
    return true;
}
inline double read(Root& r, const char* path) {
    double out;
    return readNumber(r, path, out) ? out : -1;
}
inline bool call(Root& r, const char* path, const Value* args = nullptr, U32 n = 0) {
    Value result;
    return r.invoke(path, &result, args, n);
}
// getBounds returns a rectangle in the supplied root's coordinate space.
// Only numeric values survive this callback.
inline bool bounds(Root& r, const Value& root, const char* path, Box& area) {
    Value rect;
    return r.invoke(path,&rect,&root,1) && rect.objectOf(8) && r.set("root.f3Rect",&rect) &&
           readNumber(r,"root.f3Rect.x",area.x) && readNumber(r,"root.f3Rect.y",area.y) &&
           readNumber(r,"root.f3Rect.width",area.w) && readNumber(r,"root.f3Rect.height",area.h) &&
           area.valid();
}
inline bool create(Root& r, Value& v, const char* name, U32 type, const Value* args = nullptr, U32 n = 0) {
    using Create = void (*)(Root*, Value*, const char*, const Value*, U32);
    reinterpret_cast<Create>(r.methods[0x2e])(&r, &v, name, args, n);
    return v.objectOf(type);
}
inline bool string(Root& r, Value& v, const char* s) {
    using String = void (*)(Root*, Value*, const char*);
    reinterpret_cast<String>(r.methods[0x2c])(&r, &v, s);
    return v.objectOf(6);
}

// GFxFunctionHandler::Args from the F4SE SDK.
struct Args { Value* result; View* movie; Value* self; void* reserved; Value* values; U32 count; };
struct Listener;
struct Dispatch {
    void (*destroy)(Listener*, U32);
    void (*invoke)(Listener*, Args*);
};
struct Handler;
struct Listener {
    const Dispatch* methods;
    int32_t references;
    Handler* owner;
};
using Diagnostic = void (*)(const char*, U32);
struct RGB {
    double red, green, blue;
    bool valid() const {
        return red >= 0 && red <= 1 && green >= 0 && green <= 1 && blue >= 0 && blue <= 1;
    }
    __attribute__((noinline)) bool operator==(const RGB& other) const {
        return red == other.red && green == other.green && blue == other.blue;
    }
    U32 packed() const {
        return (U32(red*255+0.5)<<16) | (U32(green*255+0.5)<<8) | U32(blue*255+0.5);
    }
};
struct Handler {
    Listener tick, press, focus;
    RGB original, applied, palette;
    U32 colourCountdown, dimMask, checkMask;
    U32 busy, stamp, frames;
    const Button* held;
#ifdef F3_DIAGNOSTICS
    Diagnostic log;
#else
    static constexpr Diagnostic log = nullptr;
#endif
    enum State { pending, loading, bound, failed } state;
    double artY, heldAlpha, listTop, rowTop, rowHeight;
    Box selected;
    Shift origin, appliedShift;
    int width;
    bool active, shown, settling, recoloured, keptVisible;
};
static_assert(offsetof(Listener, references) == 8 && offsetof(Args, values) == 0x20);
inline Handler* current;
inline void (*menuSound)(const char*);
inline U32 revision;
inline void promptsChanged() { __atomic_add_fetch(&revision, 1u, __ATOMIC_RELEASE); }

// Like MCM, take the tint from a control the game colours at full brightness.
// Flash returns a copy of ColorTransform. Edit the destination snapshot only,
// preserving its alpha and offsets, then assign it back to the outer button.
inline bool snapshot(Root& r, const char* path, Value& transform, RGB& rgb) {
    if (!r.get(&transform, path) || !transform.objectOf(8) ||
        !r.set(paths.swatch, &transform)) return false;
    rgb = {read(r, paths.swatchRedMultiplier), read(r, paths.swatchGreenMultiplier),
           read(r, paths.swatchBlueMultiplier)};
    return rgb.valid();
}
// The last snapshot binds the editable copy to swatch inside the movie.
inline bool applyRGB(Root& r, const Value& destination, const RGB& rgb, const char* path) {
    return number(r, paths.swatchRedMultiplier, rgb.red) &&
           number(r, paths.swatchGreenMultiplier, rgb.green) &&
           number(r, paths.swatchBlueMultiplier, rgb.blue) &&
           r.set(path, &destination);
}

// DialogueMenu dims individual buttons to 40%. Allow for Flash rounding
// but don't treat a different speech challenge colour as a used reply.
inline constexpr double wheelUsedStrength = 0.4, listUsedStrength = 0.65;
inline bool dimmed(const RGB& button, const RGB& full) {
    auto matches = [](double channel, double reference) {
        const double delta = channel - wheelUsedStrength*reference;
        return delta >= -0.008 && delta <= 0.008;
    };
    return !(button == full) && matches(button.red, full.red) &&
           matches(button.green, full.green) && matches(button.blue, full.blue);
}
inline constexpr RGB identity{1,1,1};
inline bool tintClip(Root& r, const char* path, const RGB& tint) {
    Value clip;
    RGB old;
    return snapshot(r, path, clip, old) && (old == tint || applyRGB(r, clip, tint, path));
}
inline void tintRows(Root& r, Handler& h, U32 mask) {
    for (int i = 0; i < 4; ++i) {
        const U32 bit = 1u << i;
        if (!((h.dimMask ^ mask) & bit)) continue;
        // The native list switches the text to black on selection.
        // Tint just that field so black stays black and the bar stays bright.
        const double value = mask & bit ? listUsedStrength : 1;
        if (tintClip(r, buttons[i].textColour, {value, value, value})) h.dimMask ^= bit;
        else if (h.log) h.log("hud-row-tint-failed", i);
    }
}
inline void clearChecks(Root& r, Handler& h) {
    if (!h.checkMask) return;
    for (const auto& b : buttons) tintClip(r, b.rowColour, identity);
    tintClip(r, paths.bracketColour, identity);
    h.checkMask = 0;
}
inline bool bindBrackets(Root& r) {
    // UpdateBrackets appends the pair after the list.
    const Value index(1);
    Value frame;
    return read(r, paths.numChildren) == 2 &&
           r.invoke(paths.getChildAt, &frame, &index, 1) &&
           frame.objectOf(10) && r.set(paths.frameClip, &frame);
}
// A green parent would remove the red channel from a speech check. On
// these pages only, give the parent a neutral tint and colour each native
// entry (including its highlight) and the bracket pair independently.
inline bool colourPage(Root& r, Handler& h, const RGB& full, const RGB* wheel) {
    for (int i = 0; i < 4; ++i) {
        const bool check = h.checkMask & (1u << i);
        if (check && !wheel) continue; // HUD slider change, keep the game's checks.
        if (!tintClip(r, buttons[i].rowColour, check ? wheel[i] : full)) return false;
    }
    h.palette = full;
    return tintClip(r, paths.bracketColour, full);
}
inline void syncRows(Root& r, Handler& h, const RGB& full, const RGB& question) {
    RGB wheel[4];
    wheel[0] = question;
    U32 used = 0;
    for (int i = 0; i < 4; ++i) {
        Value clip;
        if (i && !snapshot(r, buttons[i].colour, clip, wheel[i])) {
            wheel[i] = full;
            if (h.log) h.log("hud-row-colour-unavailable", i);
            continue;
        }
        if (dimmed(wheel[i], full)) used |= 1u << i;
        else if (!(wheel[i] == full)) {
            h.checkMask |= 1u << i;
            if (h.log) h.log("hud-check-colour", (U32(i)<<24) | wheel[i].packed());
        }
    }
    tintRows(r, h, used);
    if (h.checkMask) {
        const U32 checks = h.checkMask;
        if (!bindBrackets(r)) h.checkMask = 0;
        else if (!colourPage(r, h, full, wheel)) clearChecks(r, h);
        if (!h.checkMask && h.log) h.log("hud-check-tint-failed", checks);
    }
    if (h.log) h.log("hud-dim-mask", h.dimMask);
}
inline void logAlpha(Root& r, Diagnostic log) {
    const double value = read(r, listHost.opacity);
    if (value >= 0 && value <= 1) log("hud-alpha", U32(value*100+0.5));
    else log("hud-alpha-unavailable", 0);
}
inline void syncColour(Root& r, Handler& h, bool first) {
    const char* path = h.held ? replyHost.colour : listHost.colour;
    Value reference, destination;
    RGB full, actual;
    if (!snapshot(r, paths.colourSource, reference, full)) {
        if (first && h.log) h.log("hud-colour-source-unavailable", 0);
        return;
    }
    if (!snapshot(r, path, destination, actual)) {
        if (first && h.log) h.log("hud-colour-target-unavailable", 0);
        return;
    }
    if (h.recoloured && !(actual == h.applied)) h.recoloured = false;
    if (first && h.log) {
        h.log("hud-colour-source", full.packed());
        h.log("hud-colour-before", actual.packed());
    }
    // Read the original Question before changing it. Confirmation moves
    // these same entries to Neutral, so it must keep the same parent tint.
    const bool refresh = !h.held && (first || (h.checkMask && !(full == h.palette)));
    if (refresh) {
        if (first) syncRows(r, h, full, actual);
        else if (!colourPage(r, h, full, nullptr)) clearChecks(r, h);
    }
    const RGB& wanted = h.checkMask ? identity : full;
    if (!(actual == wanted)) {
        if ((refresh && !r.set(paths.swatch, &destination)) || !applyRGB(r, destination, wanted, path)) {
            clearChecks(r, h);
            if (first && h.log) h.log("hud-colour-write-failed", 0);
            return;
        }
        if (!h.recoloured) h.original = actual;
        h.applied = wanted;
        h.recoloured = true;
    }
    if (first && h.log) {
        Value check;
        RGB result;
        if (snapshot(r, path, check, result)) {
            h.log(result == wanted ? "hud-colour-applied" : "hud-colour-mismatch", result.packed());
        } else h.log("hud-colour-readback-failed", 0);
    }
}
inline void restoreColour(Root& r, Handler& h) {
    if (!h.recoloured) return;
    const char* path = h.held ? replyHost.colour : listHost.colour;
    h.recoloured = false;
    Value destination;
    RGB actual;
    // A new prompt or speech check may already own a different button colour.
    if (snapshot(r, path, destination, actual) && actual == h.applied)
        applyRGB(r, destination, h.original, path);
}

inline bool listen(Root& r, const char* path, const char* event, Listener* listener, int priority = 0) {
    using Function = void (*)(Root*, Value*, Listener*, void*);
    Value args[4] = {{}, {}, Value(false), Value(priority)};
    if (!string(r, args[0], event)) return false;
    reinterpret_cast<Function>(r.methods[0x30])(&r, &args[1], listener, nullptr);
    return args[1].object && call(r, path, args, priority ? 4 : 2);
}

// Keep the source movies off stage. Only the list and its row artwork
// join the dialogue display tree.
inline bool loadMovie(Root& r, const char* slot, const char* method, const char* asset) {
    // The movies define PlatformChangeEvent. Inherit the dialogue movie's
    // type so the list accepts the existing stage's SetPlatform events.
    Value loader, path, parent, context[2] = {Value(false), {}}, args[2];
    return create(r, loader, "flash.display.Loader", 10) &&
           r.set(slot, &loader) &&
           string(r, path, asset) &&
           create(r, args[0], "flash.net.URLRequest", 8, &path, 1) &&
           r.get(&parent, "root.loaderInfo.applicationDomain") &&
           parent.objectOf(8) &&
           create(r, context[1], "flash.system.ApplicationDomain", 8, &parent, 1) &&
           create(r, args[1], "flash.system.LoaderContext", 8, context, 2) &&
           call(r, method, args, 2);
}
inline bool load(Root& r) {
    return loadMovie(r, paths.loader, paths.load, "Workshop_CaravanMenu.swf") &&
           loadMovie(r, paths.lootLoader, paths.loadLoot, "HUDMenu.swf");
}

// QuickContainerItem.data sizes an inventory column on every selection.
// Give its actual name and selection clips to the multiline scrolling entry
// instead, so the list retains wrapping, hit testing and selection events.
inline bool replacePart(Root& r, const Button& row, const char* slot, const char* source) {
    Value old, part;
    return r.get(&old, slot) && old.objectOf(10) && r.get(&part, source) && part.objectOf(10) &&
           call(r, row.removePart, &old, 1) && r.set(slot, &part) &&
           call(r, row.addPart, &part, 1);
}
inline constexpr int fieldInset = 20;
// The unused caravan entries retain their original 1.25-unit left stroke.
inline constexpr double rowOrigin = 1.25;
inline bool bindLootRow(Root& r, int i) {
    char path[] = "root.Menu_mc.FadeHolder_mc.f3Loot.content.CenterGroup_mc.QuickContainerWidget_mc.ListItems_mc.ItemText0";
    path[sizeof(path)-2] += i;
    const Button& row = buttons[i];
    Value item;
    return r.get(&item, path) && item.objectOf(10) && r.set(paths.donor, &item) &&
           replacePart(r, row, row.border, paths.indicator) &&
           replacePart(r, row, row.field, paths.itemName) &&
           number(r, row.borderX, -rowOrigin) && number(r, row.borderY, 0) &&
           number(r, row.fieldX, fieldInset/2-rowOrigin) && number(r, row.fieldY, 0) &&
           text(r, row.autoSize, "none") && flag(r, row.multiline, true) &&
           flag(r, row.wrap, true) && flag(r, row.selectable, false) && flag(r, row.fieldMouse, false);
}
inline bool mount(Root& r, const char* from, const char* to) {
    Value clip;
    return r.get(&clip, from) && clip.objectOf(10) &&
           r.set(to, &clip) && call(r, paths.addChild, &clip, 1);
}

// The list owns its entries, text format, selection and hit regions. Give
// its native multiline layout the dialogue viewport instead of the narrow
// settlement name column. Only the surrounding HUD clips need the result.
// The stock border's origin sits about 0.5% in from the left edge.
// Compensate at the current width so the brackets stay centred.
inline constexpr int minWidth = 320, maxWidth = 800, maxHeight = 440, bottom = 180;
// Insets include the outer half of the native two-unit bracket stroke.
inline constexpr int padX = 12, padY = 7, stroke = 1;
inline bool resize(Root& r, Handler& h, int width) {
    if (h.width == width) return true;
    const int listWidth = width - 2*padX;
    if (!number(r, paths.listBorderWidth, listWidth) ||
        !number(r, paths.listBorderX, listWidth*0.005-rowOrigin)) return false;
    for (const auto& b : buttons)
        if (!number(r, b.borderWidth, listWidth) || !number(r, b.fieldWidth, listWidth-fieldInset))
            return false;
    h.width = width;
    return true;
}
// Measure the captions at full width. Keep the native
// wrapping and row heights if any reply already needs more than one line.
inline int fittedWidth(Root& r) {
    double longest = 0;
    for (const auto& b : buttons) {
        if (read(r, b.lines) != 1) return maxWidth;
        const double measured = read(r, b.textWidth);
        if (!(measured > 0 && measured < maxWidth)) return maxWidth;
        if (longest < measured) longest = measured;
    }
    // Include Flash's four-unit text gutter, then round up to an even width
    // with room for fractional glyph advances.
    const int width = (int(longest) + 2*padX + fieldInset + 8) & ~1;
    return width < minWidth ? minWidth : width > maxWidth ? maxWidth : width;
}
inline bool bind(Root& r, Handler& h) {
    Value group;
    if (!create(r, group, "Shared.AS3.BSUIComponent", 10) || !r.set(paths.group, &group) ||
        !flag(r, paths.visible, false) ||
        !mount(r, paths.caravan, paths.choices)) return false;
    // BSUIComponent draws its own brackets around the list at the final
    // dimensions. The 2-unit stroke extends one unit past the padded bounds.
    if (!text(r, paths.bracketStyle, "vertical")) return false;
    struct Setting { uint16_t offset, value; };
    static constexpr Setting settings[] = {
        {offsetof(MenuPaths, bracketLineWidth), 2}, {offsetof(MenuPaths, bracketCornerLength), 10},
        {offsetof(MenuPaths, bracketPaddingX), padX-stroke}, {offsetof(MenuPaths, bracketPaddingY), padY-stroke},
        {offsetof(MenuPaths, listY), padY},
        {offsetof(MenuPaths, listBorderY), 0}, {offsetof(MenuPaths, listScrollUpY), 0}
    };
    for (const auto& setting : settings)
        if (!number(r, reinterpret_cast<const char*>(&paths) + setting.offset, setting.value)) return false;
    if (!number(r, paths.listX, padX+rowOrigin) || !text(r, paths.listTextOption, "Multi-Line")) return false;
    for (int i = 0; i < 4; ++i) {
        const Value index(i);
        Value entry;
        if (!r.invoke(paths.clipByIndex, &entry, &index, 1) ||
            !entry.objectOf(10) || !r.set(buttons[i].row, &entry) || !bindLootRow(r, i)) return false;
    }
    if (!listen(r, paths.listAddEventListener, "BSScrollingList::itemPress", &h.press, 500)) return false;
    // The list requests focus audio only on user navigation. Setting its
    // selectedIndex while laying out a page or confirmation stays silent.
    if (menuSound && !listen(r, paths.listAddEventListener, "BSScrollingList::playFocusSound", &h.focus)) {
        if (h.log) h.log("focus-sound-unavailable", 0);
    }
    return true;
}

// SetEntryText accepts HTML. Escape literal markup in dialogue strings.
inline bool literal(Buffer& out, const char* p) {
    for (; *p; ++p) {
        const char c[] = {*p, 0};
        if (!out.append(*p == '<' ? "&lt;" : *p == '>' ? "&gt;" : *p == '&' ? "&amp;" : c)) return false;
    }
    return true;
}
inline bool (*appendCaption)(Buffer&, U32, const char*);
inline bool reply(Root& r, U32 index, Value& entry) {
    const auto& b = buttons[index];
    Value label;
    if (!r.get(&label, b.caption)) return false;
    const char* caption = label.asString();
    if (!caption || !*caption) return false;
    Buffer line;
    line.clear();
    return (appendCaption ? appendCaption(line, 3-index, caption) : literal(line, caption)) &&
           create(r, entry, "Object", 8) &&
           r.set(paths.reply, &entry) && text(r, paths.replyText, line.bytes);
}

// Only one host carries the HUD at a time. The original wheel timelines
// keep running, including the alpha of the player's chosen button.
inline bool moveGroup(Root& r, const char* method) {
    Value group;
    return r.get(&group, paths.group) && group.objectOf(10) &&
           call(r, method, &group, 1);
}
inline void detach(Root& r, Handler& h) {
    if (!h.shown) return;
    const Button& host = h.held ? replyHost : listHost;
    restoreColour(r, h);
    number(r, host.opacity, 0);
    flag(r, host.children, false);
    flag(r, paths.visible, false);
    moveGroup(r, host.remove);
    number(r, host.artY, h.artY);
    number(r, host.scaleX, 1);
    number(r, host.scaleY, 1);
    if (h.keptVisible) {
        // Leave a new page alone if the game already restarted this button.
        if (read(r, replyHost.currentFrame) == 1) flag(r, replyHost.visible, false);
        h.keptVisible = false;
    }
    h.shown = false;
}
inline void hide(Root& r, Handler& h) {
    detach(r, h);
    clearChecks(r, h);
    tintRows(r, h, 0);
    if (h.held) {
        // InvalidateData lays out the four original rows on the next page.
        for (const auto& b : buttons) number(r, b.rowScaleY, 1);
        h.held = nullptr;
    }
}
inline bool brackets(Root& r, bool enabled) {
    const Value update(true);
    return flag(r, paths.bShowBrackets, enabled) && call(r, paths.updateBrackets, &update, 1);
}
// Convert a screen-space correction back into holder units using the
// selected row's actual zoom. Always start at the original list position.
inline bool avoidHUD(Root& r, Handler& h) {
    if (!h.selected.valid()) return true;
    Shift d{};
    if (!hudLayout.resolve(h.selected,d)) return true;
    if (d.x==h.appliedShift.x && d.y==h.appliedShift.y) return true;
    const double x=h.origin.x+d.x*(h.width-2*padX)/h.selected.w;
    const double y=h.origin.y+d.y*h.rowHeight/h.selected.h;
    if (!number(r, paths.x,x) || !number(r, paths.y,y) ||
        !number(r,replyHost.artY,y+padY+h.rowHeight/2)) return false;
    h.appliedShift=d;
    return true;
}
inline bool show(Root& r, Handler& h, double height) {
    const bool single = h.held != nullptr;
    const Button& host = single ? replyHost : listHost;
    double x, y;
    if (!(height > 0 && height <= maxHeight) ||
        !readNumber(r, host.x, x) || !readNumber(r, host.y, y) ||
        !readNumber(r, host.artY, h.artY)) return false;
    if (!single) h.listTop=bottom-2*padY-height;
    const double top=h.listTop+(single ? h.rowTop : 0)-y;
    h.origin={-h.width/2.0-x,top};
    if (!brackets(r, false) || !number(r, paths.listBorderHeight, height) ||
        !number(r, paths.listScrollDownY, height-8) || (!single && !brackets(r, true)) ||
        !number(r, paths.x, h.origin.x) || !number(r, paths.y, top) ||
        !moveGroup(r, host.add)) return false;
    h.shown = true;
    // Collapse the artwork inside Holder. Transforming Holder itself
    // overrides its timeline and stops the native alpha fade.
    // The HUD renderer applies the slider to the composited result.
    // Keep Flash and the native background mask at full strength here.
    if (!number(r, host.scaleX, 0) || !number(r, host.scaleY, 0) ||
        !number(r, host.artY, top+padY+height/2) ||
        !flag(r, host.children, !single) || !flag(r, paths.visible, true) ||
        !number(r, host.opacity, 1)) return false;
    syncColour(r, h, true);
    h.colourCountdown = 1;
    return true;
}
inline bool fit(Root& r, Handler& h) {
    const int width = fittedWidth(r);
    const int previous = h.width;
    if (width >= previous) return true;
    if (!resize(r, h, width)) return false;
    // Keep the previous width if a replacement font adds a line.
    for (const auto& b : buttons) {
        if (read(r, b.lines) != 1) return resize(r, h, previous);
    }
    return true;
}
inline bool populate(Root& r, Handler& h) {
    Value rows[4], array;
    for (int i = 0; i < 4; ++i)
        if (!reply(r, i, rows[i])) return false;
    if (!create(r, array, "Array", 9, rows, 4) || !resize(r, h, maxWidth) ||
        !number(r, paths.listBorderHeight, maxHeight) ||
        !number(r, paths.listSelectedIndex, -1) || !r.set(paths.listEntryList, &array) ||
        !call(r, paths.invalidate) || read(r, paths.listItemsShown) != 4) return false;
    if (!fit(r, h)) return false;
    return show(r, h, read(r, paths.listShownItemsHeight));
}

inline bool confirm(Root& r, Handler& h, U32 index) {
    const auto& selected = buttons[index];
    // Record the row before changing selection, siblings or parents.
    if (!readNumber(r,selected.rowY,h.rowTop) || !readNumber(r,selected.rowHeight,h.rowHeight) ||
        !(h.rowTop>=0 && h.rowTop<maxHeight && h.rowHeight>0 && h.rowHeight<=maxHeight)) return false;
    h.appliedShift={};
    Value root;
    if (!r.get(&root,"root") || !root.objectOf(10) || !bounds(r,root,selected.rowBounds,h.selected))
        h.selected={};
    // Hiding the shaded target removes its background. Reuse the same
    // selected row under the unshaded button for the native fade.
    detach(r, h);
    h.held = &selected;
    h.heldAlpha = 1;
    // Keep the selected entry, its wrapping and its tint.
    // Invisible clips still contribute to the HUD shader's bounds.
    if (!number(r, paths.listSelectedIndex, index)) return false;
    for (const auto& b : buttons) {
        if (!number(r, b.rowY, 0) ||
            (&b != &selected && !number(r, b.rowScaleY, 0))) return false;
    }
    if (!show(r,h,h.rowHeight) || !avoidHUD(r,h)) return false;
    if (h.log) h.log("hud-confirm", index);
    return true;
}

// When a different button wins, Neutral finishes its shorter fade first.
// Its timeline hides the outer clip on frame one. Only its artwork should
// disappear while the selected reply still has time left.
inline void keepReplyVisible(Root& r, Handler& h) {
    if (h.held == &buttons[1] || h.keptVisible) return;
    Value visible;
    if (r.get(&visible, replyHost.visible) && visible.type == 2 && !visible.boolean)
        h.keptVisible = flag(r, replyHost.visible, true);
}

// Leave the four input handlers and fade timelines running, including
// controller presses. Only the list should be clickable while it is up.
inline bool wheel(Root& r, bool on) {
    bool ok = true;
    for (const auto& b : buttons) {
        ok &= number(r, b.opacity, on ? 1 : 0);
        ok &= flag(r, b.mouse, on);
        ok &= flag(r, b.children, on);
    }
    return ok;
}
inline void fallback(Handler& h, Root& r) {
    if (h.shown) hide(r, h);
    if (h.active) wheel(r, true);
    h.shown = h.active = false;
    h.state = Handler::failed;
    if (h.log) h.log("wheel-fallback", h.frames);
}
struct Unlock {
    Handler* h;
    ~Unlock() { __atomic_store_n(&h->busy, 0u, __ATOMIC_RELEASE); }
};
inline void listEvent(Listener* listener, Args* args) {
    auto* h = listener->owner;
    if (!args || !args->movie || !args->movie->root || !args->count || !args->values) return;
    Root& r = *args->movie->root;
    if (listener == &h->press) {
        // Consume only itemPress before the workshop destination prompt.
        Value empty;
        empty.type = 1;
        if (!r.set(paths.f3Event, args->values)) return;
        const bool stopped = call(r, paths.stopEvent);
        r.set(paths.f3Event, &empty);
        if (!stopped) return;
    }
    if (h != __atomic_load_n(&current, __ATOMIC_ACQUIRE) ||
        __atomic_exchange_n(&h->busy, 1u, __ATOMIC_ACQUIRE)) return;
    Unlock unlock{h};
    if (!h->shown || h->held || h->stamp != __atomic_load_n(&revision, __ATOMIC_ACQUIRE)) return;
    const double index = read(r, paths.listSelectedIndex);
    if (!(index >= 0 && index < 4) || index != int(index)) return;
    if (listener == &h->focus) {
        if (menuSound) menuSound("UIMenuFocus");
        return;
    }
    Value input[2] = {{}, Value(true)}, handled;
    if (!string(r, input[0], bindings[int(index)].action)) return;
    constexpr auto path = "root.Menu_mc.ProcessUserEvent";
    if (r.invoke(path, &handled, input, 2) && handled.type == 2 && handled.boolean) {
        input[1].boolean = false;
        call(r, path, input, 2);
    }
}

inline bool chosen(Root& r, const Button& b) {
    Value label;
    if (!r.get(&label, b.timeline)) return false;
    const char* p = label.asString();
    if (!p) return false;
    for (char c : "slowHideButton") if (*p++ != c) return false;
    return true;
}
inline void frame(Listener* listener, Args* args) {
    auto* h = listener->owner;
    if (!args || !args->movie || !args->movie->root ||
        h != __atomic_load_n(&current, __ATOMIC_ACQUIRE) ||
        __atomic_exchange_n(&h->busy, 1u, __ATOMIC_ACQUIRE)) return;
    Unlock unlock{h};
    if (h->state == Handler::failed) return;
    hudLayout.advance(h->state==Handler::bound && (h->shown || h->settling),
                      h->held!=nullptr || !h->shown);
    Root& r = *args->movie->root;
    const U32 stamp = __atomic_load_n(&revision, __ATOMIC_ACQUIRE);
    // A single selected reply can remain opaque while the others fade.
    // On an idle page two samples suffice to distinguish that case.
    bool complete = true, opening = false;
    for (const auto& b : buttons) {
        const double alpha = read(r, b.alpha);
        if (alpha < 0) { fallback(*h, r); return; }
        if (alpha > 0) opening = true;
        if (alpha < 0.99) {
            complete = false;
            if (opening || h->state != Handler::pending) break;
        }
        if (&b == buttons+1 && h->shown && !h->held && stamp == h->stamp) {
            // Check once after the first render, then periodically for HUD
            // colour changes or a new game tint without rebuilding the list.
            if (--h->colourCountdown == 0) {
                syncColour(r, *h, false);
                h->colourCountdown = 15;
            }
            return;
        }
    }
    if (h->state == Handler::pending && opening) {
        // Start during the first button fade, before the wheel flashes.
        if (h->log) h->log("hud-request", stamp);
        h->active = true;
        if (!wheel(r, false) || !load(r)) { fallback(*h, r); return; }
        h->state = Handler::loading;
        return;
    }
    if (h->held && complete) {
        if (stamp != h->stamp) h->recoloured = false;
        hide(r, *h);
    }
    if (!complete) {
        h->settling = false;
        if (!h->shown) return;
        if (stamp != h->stamp) {
            h->recoloured = false;
            hide(r, *h);
            return;
        }
        if (!h->held) {
            // Only the confirmed button runs slowHideButton. Closing or
            // walking away can fade all four without selecting any of them.
            for (U32 i = 0; i < 4; ++i) {
                if (!chosen(r, buttons[i])) continue;
                // All input devices reach the chosen timeline once. Mouse
                // itemPress only forwards the action to DialogueMenu.
                if (menuSound) menuSound("UIMenuOK");
                if (!confirm(r, *h, i)) {
                    if (h->log) h->log("hud-confirm-failed", i);
                    hide(r, *h);
                    return;
                }
                break;
            }
        }
        const double fade = h->held && chosen(r, *h->held) ? read(r, h->held->alpha) : 0;
        if (!(fade > 0 && fade <= 1)) {
            hide(r, *h);
            return;
        }
        if (!avoidHUD(r,*h)) { hide(r,*h); return; }
        keepReplyVisible(r, *h);
        if (fade != h->heldAlpha) {
            if (!number(r, replyHost.opacity, fade)) { hide(r, *h); return; }
            h->heldAlpha = fade;
        }
        return;
    }
    if (h->state == Handler::loading) {
        Value ready, loot;
        if (!r.get(&ready, paths.caravanReady) || ready.type != 2 || !ready.boolean ||
            !r.get(&loot, paths.lootReady) || !loot.objectOf(10)) {
            if (++h->frames >= 45) fallback(*h, r);
            return;
        }
        if (h->log) h->log("hud-loaded", stamp);
        if (!bind(r, *h)) { fallback(*h, r); return; }
        h->state = Handler::bound;
        if (h->log) h->log("hud-bound", stamp);
    }
    // Wait a frame for the stock hints to finish updating the captions.
    if (!h->settling || h->stamp != stamp) {
        // A new set of buttons can replace a page without a fade. Its
        // full-bright Question can match our tint. Don't put back the old one.
        if (h->stamp != stamp) h->recoloured = false;
        if (h->shown) hide(r, *h);
        h->shown = false;
        h->stamp = stamp;
        h->settling = true;
        return;
    }
    if (h->shown) return;
    if (!populate(r, *h)) { fallback(*h, r); return; }
    if (h->log) {
        logAlpha(r, h->log);
        const double w = read(r, "root.Menu_mc.FadeHolder_mc.Question.width"), y = read(r, "root.Menu_mc.FadeHolder_mc.Question.height");
        if (w > 0 && w < 65535 && y > 0 && y < 65535)
            h->log("hud-bounds", (U32(w+0.5)<<16) | U32(y+0.5));
        h->log("hud-page", stamp);
    }
}

// Keep a process-lifetime reference per listener. A replaced movie may
// finish dispatching after its successor has already attached.
inline Dispatch tickDispatch, listDispatch;
inline void prepare() {
    // Bind callbacks once at load time so the DLL needs no saved pointers.
    preparePaths();
    auto destroy = [](Listener*, U32){};
    tickDispatch = {destroy, frame};
    listDispatch = {destroy, listEvent};
}
inline Handler handlers[8]{};
inline bool attach(View* view, void (*reset)(), Diagnostic log) {
    if (!view || !view->root) return false;
    Root& r = *view->root;
    constexpr int needed[] = {0x2c,0x2e,0x30,0x31,0x32,0x39};
    for (int index : needed) if (!r.methods[index]) return false;
    for (const auto& button : buttons) {
        Value label;
        if (!r.get(&label, button.caption) || !label.asString() || read(r, button.alpha) < 0) return false;
    }
    __atomic_store_n(&current, static_cast<Handler*>(nullptr), __ATOMIC_RELEASE);
    reset();
    for (auto& h : handlers) {
        if (__atomic_exchange_n(&h.busy, 1u, __ATOMIC_ACQUIRE)) continue;
        Unlock unlock{&h};
        if (!h.tick.methods) {
            h.tick = {&tickDispatch, 1, &h};
            h.press = {&listDispatch, 1, &h};
            h.focus = {&listDispatch, 1, &h};
        }
        if (__atomic_load_n(&h.tick.references, __ATOMIC_ACQUIRE) != 1 ||
            __atomic_load_n(&h.press.references, __ATOMIC_ACQUIRE) != 1 ||
            __atomic_load_n(&h.focus.references, __ATOMIC_ACQUIRE) != 1) continue;
        h.state = Handler::pending;
        h.held = nullptr;
        h.keptVisible = false;
        h.recoloured = false;
        h.checkMask = h.dimMask = h.width = 0;
        h.frames = h.stamp = 0;
        h.settling = false;
        h.active = h.shown = false;
#ifdef F3_DIAGNOSTICS
        h.log = log;
#endif
        if (!listen(r, "root.Menu_mc.addEventListener", "enterFrame", &h.tick)) return false;
        // The engine reads this property when it constructs the shader target.
        // Request it at movie initialization, before loading the workshop clips.
        h.active = number(r, listHost.opacity, 0);
        const bool shade = h.active && flag(r, listHost.shade, true);
        const bool plain = flag(r, replyHost.shade, false);
        if (log) {
            Value property;
            const bool set = shade && r.get(&property, listHost.shade) &&
                             property.type == 2 && property.boolean;
            log(set ? "hud-shade-request" : "hud-shade-unavailable", 0);
            Value unshaded;
            const bool off = plain && r.get(&unshaded, replyHost.shade) &&
                             unshaded.type == 2 && !unshaded.boolean;
            log(off ? "hud-plain-request" : "hud-plain-unavailable", 0);
        }
        __atomic_store_n(&current, &h, __ATOMIC_RELEASE);
        if (log) log("hud-watching", 0);
        return true;
    }
    return false;
}
}
