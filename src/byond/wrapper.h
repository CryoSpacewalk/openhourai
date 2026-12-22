// Per-frame wrapper around a BYOND display record.
#pragma once

#include "byond/byond_types.h"

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4201) // nameless struct/union
#endif

inline bool HpInRange(const ByondDisplayRec* d) {
    const int hp = static_cast<int>(static_cast<double>(d->hp) * 100.05);
    return hp >= 380 && hp <= 500;
}

extern long long g_trackedWrappersLive; // live-wrapper counter ("btc")

ByondTypeRec* LookupObject(Cid r);

struct Wrapper {
    union {
        struct {
            int kind; // +0 record+0x0c (1 = mob, 2 = obj)
            int id;   // +4 record+0x10
        };
        Cid                ref;
        unsigned long long bits;
    };
    ByondDisplayRec* disp;
    ByondTypeRec*    typeRec;

    Wrapper() : bits(0), disp(nullptr), typeRec(nullptr) {}
    explicit Wrapper(ByondDisplayRec* r) : Wrapper() {
        disp = r;
        SetRef(r->ref);
        ++g_trackedWrappersLive;
    }
    ~Wrapper() { --g_trackedWrappersLive; }

    void               SetRef(Cid o) { ref = o; typeRec = LookupObject(o); }
    unsigned long long CidU64() const { return bits; }
    long long          CidI64() const { return static_cast<long long>(bits); }
    unsigned char      GetAlpha() const { return disp ? disp->alpha : 0; }
    short              GetX() const { return disp ? disp->x : 0; }
    short              GetY() const { return disp ? disp->y : 0; }
    void               SetAlpha(unsigned char a) { if (disp) disp->alpha = a; }
};

#ifdef _MSC_VER
#pragma warning(pop)
#endif
