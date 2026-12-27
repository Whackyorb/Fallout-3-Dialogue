#pragma once

namespace f3::ui {
// Defaults are the 0.2.0 layout. The single setting list also drives the
// packaged MCM menu and default INI via tools/package.py.
// key, default, min, max, step (0 = switch, -1 = RGB text, -2 = choice), label, help
#define F3_SETTINGS(X) \
 X(iFontSize,100,75,125,5,"Font size (%)","Scales the text and matching button icons together.") \
 X(iCapitalisation,0,0,1,-2,"Capitalisation","Original keeps names and acronyms as written in the dialogue.") \
 X(bIcons,1,0,1,0,"Button icons","Hide the icons to leave more room for text. Controls stay the same.") \
 X(iSpacing,0,0,20,1,"Row spacing","Extra space between replies.") \
 X(iLeft,15,0,30,1,"Left padding (%)","Space from the left edge as a percentage of screen width.") \
 X(iRight,15,0,30,1,"Right padding (%)","Space from the right edge. The panel fills the width between both edges.") \
 X(iBottom,15,0,40,1,"Bottom padding (%)","Distance above the bottom of the screen. Larger values move the list up.") \
 X(sText,0xffffff,0,0,-1,"Reply colour","Normal replies. Default 255, 255, 255.") \
 X(sHighlight,0xffffff,0,0,-1,"Highlight colour","Hovered or pressed reply. Default 255, 255, 255.") \
 X(sBackground,0x091b0f,0,0,-1,"Background colour","Panel behind replies. Default 9, 27, 15.") \
 X(sColumn,0x142f1e,0,0,-1,"Icon column colour","Strip behind button icons. Default 20, 47, 30.")

struct Options {
#define FIELD(key,init,low,high,step,label,help) int key = 0;
    F3_SETTINGS(FIELD)
#undef FIELD
    // Unused listener slots remain zero-initialized in the DLL.
    constexpr Options(bool defaults = true) {
#define INIT(key,init,low,high,step,label,help) key = defaults ? init : 0;
        F3_SETTINGS(INIT)
#undef INIT
    }

    // Standalone uses the exact original movie coordinates. MCM uses
    // percentages of the dialogue movie's logical stage, before HUD scaling.
    bool padding = false;
    int screenWidth = 1280, screenHeight = 720;
    double anchorX = 640, anchorY = 468;
    int color(bool active) const { return active ? sHighlight : sText; }
    bool customTextColors() const { return sText != 0xffffff || sHighlight != 0xffffff; }
    double scale() const { return iFontSize * 9 / 1000.0; }
    int width() const {
        return padding ? int(screenWidth * (100-iLeft-iRight) / (100 * scale()) + 0.5) : 980;
    }
    int bottom() const {
        return padding ? int(screenHeight * (100-iBottom) / 100.0 - anchorY + 0.5) : 144;
    }
    int inset() const { return bIcons ? 60 : 15; }
    int labelWidth() const { return width() - inset() - 20; }
    double origin(int left) const {
        return screenWidth * iLeft / 100.0 - anchorX - left * scale();
    }
};

inline void skipSpace(const char*& p) {
    while (*p == ' ' || *p == '\t') ++p;
}

// Only commit a complete RGB triplet or six-digit hex color.
inline void parseColor(int& dest, const char* p) {
    skipSpace(p);
    int color = 0;
    if (*p == '#') {
        ++p;
        for (int i=0; i<6; ++i) {
            int c = *p++;
            if (c >= '0' && c <= '9') c -= '0';
            else if ((c|32) >= 'a' && (c|32) <= 'f') c = (c|32) - 'a' + 10;
            else return;
            color = color*16 + c;
        }
    } else {
        for (int i=0; i<3; ++i) {
            if (i && *p++ != ',') return;
            skipSpace(p);
            if (*p < '0' || *p > '9') return;
            int n = 0;
            while (*p >= '0' && *p <= '9') {
                n = 10*n + (*p++ - '0');
                if (n > 255) return;
            }
            color = color*256 + n;
            skipSpace(p);
        }
    }
    skipSpace(p);
    if (!*p) dest = color;
}

// GetPrivateProfileSectionA returns NUL-separated key=value strings.
// Parse signed integers strictly and reject malformed overrides.
inline void parseSettings(Options& opts, const char* section) {
    struct Field { const char* name; int Options::*member; int low, high; };
#define ENTRY(key,init,low,high,step,label,help) {#key, &Options::key, low, high},
    static constexpr Field fields[] = { F3_SETTINGS(ENTRY) };
#undef ENTRY
    while (*section) {
        const char* start = section;
        while (*section++) {}
        for (const auto& f : fields) {
            const char *key = f.name, *p = start;
            while (*key && (*p | 32) == (*key | 32)) { ++key; ++p; }
            if (*key || *p != '=') continue;
            ++p;
            if (*f.name == 's') {
                parseColor(opts.*(f.member), p);
                break;
            }
            const bool negative = *p == '-';
            if (negative) ++p;
            if (*p < '0' || *p > '9') break;
            int n = 0;
            while (*p >= '0' && *p <= '9' && n <= 1000) n = 10*n + (*p++ - '0');
            if (negative) n = -n;
            if (!*p && n >= f.low && n <= f.high) opts.*(f.member) = n;
            break;
        }
    }
}
#undef F3_SETTINGS
}
