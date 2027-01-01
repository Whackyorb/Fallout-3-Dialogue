#pragma once
#include <stdint.h>

namespace f3::ui {
// All coordinates are in the movies' 1280 by 720 design space. Never pass
// a display object between HUDMenu and DialogueMenu.
struct Box {
    double x, y, w, h;
    bool valid() const {
        return x > -4096 && y > -4096 && x < 4096 && y < 4096 &&
               w > 0 && h > 0 && w <= 4096 && h <= 4096;
    }
    double overlap(Box b) const {
        const double right = x+w < b.x+b.w ? x+w : b.x+b.w;
        const double bottom = y+h < b.y+b.h ? y+h : b.y+b.h;
        const double dx = right - (x > b.x ? x : b.x);
        const double dy = bottom - (y > b.y ? y : b.y);
        return dx > 0 && dy > 0 ? dx*dy : 0;
    }
};

struct Shift { double x, y; };

struct Occupied {
    static constexpr unsigned capacity = 32;
    Box items[capacity];
    unsigned count;

    void add(Box b) {
        if (count < capacity && b.valid() && b.overlap({0,0,1280,720})) items[count++] = b;
    }
    double covered(Box b) const {
        double total = 0;
        for (unsigned i=0; i<count; ++i) total += b.overlap(items[i]);
        return total;
    }
    Shift offset(Box row) const {
        if (!row.valid() || row.w>1280 || row.h>720 || !covered(row)) return {};
        Shift best{};
        // Give the text room when possible, but allow an exact fit.
        if (!place(row,6,best)) place(row,0,best);
        return best;
    }
    // The closest clear position either keeps an original coordinate or
    // touches a blocking edge. Test both axes together for crowded layouts.
    bool place(Box row, double gap, Shift& best) const {
        const double right = 1280-row.w, bottom = 720-row.h;
        auto clamp = [](double v,double end){ return v<0 ? 0 : v>end ? end : v; };
        double xs[2*capacity+3], ys[2*capacity+3];
        xs[0]=clamp(row.x,right); ys[0]=clamp(row.y,bottom);
        xs[1]=ys[1]=0; xs[2]=right; ys[2]=bottom;
        unsigned n=3;
        for (unsigned i=0; i<count; ++i) {
            const Box& b=items[i];
            xs[n]=b.x-row.w-gap; ys[n++]=b.y-row.h-gap;
            xs[n]=b.x+b.w+gap; ys[n++]=b.y+b.h+gap;
        }
        double overlap=1e12, distance=1e12;
        for (unsigned ix=0; ix<n; ++ix) {
            if (xs[ix]<0 || xs[ix]>right) continue;
            for (unsigned iy=0; iy<n; ++iy) {
                if (ys[iy]<0 || ys[iy]>bottom) continue;
                const Shift d{xs[ix]-row.x,ys[iy]-row.y};
                const double cost=d.x*d.x+d.y*d.y;
                if (!overlap && cost>=distance) continue;
                double area=covered({xs[ix],ys[iy],row.w,row.h});
                if (area<overlap || (area==overlap && cost<distance)) {
                    best=d;
                    overlap=area;
                    distance=cost;
                }
            }
        }
        return !overlap;
    }
};

// Request geometry only while choices are up. The two movie callbacks can
// run in either order. Skip a contested update rather than blocking GFx.
struct HUDLayout {
    uint32_t serial, request, busy, published;
    Occupied occupied;

    void advance(bool watch, bool fading) {
        ++serial;
        if (watch && (fading || !(serial%4)))
            __atomic_store_n(&request, serial, __ATOMIC_RELEASE);
    }
    void publish(uint32_t stamp, const Occupied& next) {
        if (__atomic_exchange_n(&busy,1u,__ATOMIC_ACQUIRE)) return;
        published=stamp;
        occupied.count=next.count;
        for (unsigned i=0; i<next.count; ++i) occupied.items[i]=next.items[i];
        __atomic_store_n(&busy,0u,__ATOMIC_RELEASE);
    }
    bool resolve(Box row, Shift& delta) {
        if (__atomic_exchange_n(&busy,1u,__ATOMIC_ACQUIRE)) return false;
        delta = published && serial-published <= 6 ? occupied.offset(row) : Shift{};
        __atomic_store_n(&busy,0u,__ATOMIC_RELEASE);
        return true;
    }
};
inline HUDLayout hudLayout{};
}
