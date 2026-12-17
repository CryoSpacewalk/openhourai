// Per-frame wrapper around a BYOND display record.
#pragma once
#include "byond_types.h"

// By-value 8-byte game object reference (kind + id).
struct ObjRef { char kind; int id; };
static_assert(sizeof(ObjRef) == 8, "ObjRef is 8 bytes");
inline bool HpInRange(const ByondDisplayRec* d) { int hp = (int)((double)d->hp * 100.05); return hp >= 380 && hp <= 500; }
// Single 8-byte click reference so hooks push both dwords from registers without reloading the second.
struct ClickRef { int kind; int id; };

// Typed BYOND Cid conversion helpers (same 8-byte {kind, id} layout as ObjRef / ClickRef / Wrapper header).
inline ObjRef AsObjRef(const void* p) { return *static_cast<const ObjRef*>(p); }
inline ObjRef& AsObjRefMut(void* p) { return *static_cast<ObjRef*>(p); }
inline ClickRef AsClickRef(const void* p) { return *static_cast<const ClickRef*>(p); }
inline unsigned long long AsCidU64(const void* p) { return *static_cast<const unsigned long long*>(p); }
inline int CidKind(const unsigned long long& v) { return reinterpret_cast<const ClickRef*>(&v)->kind; }
inline int CidId(const unsigned long long& v) { return reinterpret_cast<const ClickRef*>(&v)->id; }

extern long long g_trackedWrappersLive;   // live-wrapper counter ("btc")
int* LookupObject(ObjRef r);
struct Wrapper {
    union {
        struct {
            int   kind;    // +0   record+0x0c   (1 = mob, 2 = obj)
            int   id;      // +4   record+0x10
        };
        ObjRef ref;        // +0   the same 8 bytes as a by-value reference
    };
    ByondDisplayRec* disp;
    ByondTypeRec*    typeRec;
    // Explicit four-dword zeroing avoids aggregate SSE init.
    Wrapper() { disp = nullptr; kind = 0; id = 0; typeRec = nullptr; }
    // Default-parameter lookup keeps IPAA read-only on LookupObject at other callers while preventing
    // (char)w->kind forwarding across SetRef; LTCG devirtualizes lookup(o) to a direct call LookupObject.
    explicit Wrapper(ByondDisplayRec* r, int* (*lookup)(ObjRef) = &LookupObject)
        : Wrapper() { disp = r; SetRef(AsObjRef(&r->kind), lookup); ++g_trackedWrappersLive; }
    __declspec(nothrow) void SetRef(ObjRef o, int* (*lookup)(ObjRef)) { ref = o; typeRec = reinterpret_cast<ByondTypeRec*>(lookup(o)); }
    unsigned long long CidU64() const { return *reinterpret_cast<const unsigned long long*>(this); }
    long long CidI64() const { return *reinterpret_cast<const long long*>(this); }
    unsigned char GetAlpha() const { return disp ? disp->alpha : 0; }
    short GetX() const { return !disp ? 0 : disp->x; }
    short GetY() const { return !disp ? 0 : disp->y; }
    void SetAlpha(unsigned char a) { if (disp) disp->alpha = a; }
};

// DungClient::GetCidName callback (__fastcall with the game object passed in both ecx and edx).
using NameFn = const char* (__fastcall*)(void* obj, void* obj2, int kind, int id);
