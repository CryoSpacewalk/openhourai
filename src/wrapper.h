// Per-frame wrapper around one of the game's display records (operator new(0x10) in FUN_1000a5b0).
// lighting.cpp originally called this `Entry` with a "nameRec" field: it is the same object; field +0xc is the
// type record returned by LookupObject (FUN_10003490) and its +4 is the name string pointer.
#pragma once
#include "byond_types.h"
// A game object reference passed BY VALUE (8 bytes): kind read as a signed byte, id as a dword. LookupObject (FUN_10003490) and
// SafeguardAllows (FUN_10009960) take one, which is why the original's LTCG keeps them on the stack (cdecl, frame): its custom
// register convention only covers arguments of 4 bytes or less (round 55). Callers push the wrapper's first 8 bytes.
struct ObjRef { char kind; int id; };
static_assert(sizeof(ObjRef) == 8, "ObjRef is 8 bytes");
inline bool HpInRange(const unsigned char* d) { int hp = (int)((double)AsDisplay(d)->hp * 100.05); return hp >= 380 && hp <= 500; }
// Round 75: the last click's object as ONE 8-byte global (0x1005bec8): the hooks push its two dwords straight from
// registers after storing them, which needs a single object (two separate ints made LTCG reload the second one).
struct ClickRef { int kind; int id; };

extern long long g_wrapperCount_2;   // live-wrapper counter (the "btc" debug figure, tu_b_head.inc)
int* LookupObject(ObjRef r);
struct Wrapper {
    union {
        struct {
            int   kind;    // +0   record+0x0c   (1 = mob, 2 = obj)
            int   id;      // +4   record+0x10
        };
        ObjRef ref;        // +0   the same 8 bytes as a by-value reference
    };
    unsigned char* disp;   // +8   pointer to the game record itself
    int*  typeRec;     // +0xc LookupObject(kind, id)
    // Round 89: a user-written constructor. The original zeroes a new wrapper with four dword stores in this order
    // (0x1000a7c8: +8, +0, +4, +0xc) before BuildFrameObjects fills it; `new Wrapper()` on the aggregate value-initialized
    // it with one SSE store instead, and that made LTCG align BuildFrameObjects' stack to 8 (+19 B prologue; round 89 bisect).
    Wrapper() { disp = nullptr; kind = 0; id = 0; typeRec = nullptr; }
    // Round 117: BuildFrameObjects builds each wrapper with `new Wrapper(rec)`: the original computes the record pointer
    // between operator new and the zeroing stores (a constructor argument), then copies the 8-byte (kind, id) and passes it.
    // Round 215: the live-wrapper counter is incremented by the constructor itself (last statement): the original stores
    // w's home slot only after the counter's stores, i.e. w is assigned once the whole new-expression has finished.
    // Round 224 (M2): Wrapper::SetRef(ObjRef) and GetX()/GetY() close BuildFrameObjects byte-identically (WHOLE-FILE
    // SHA256 MATCH). Note for M3 emulation audit: `s_lookup` + `__declspec(nothrow)` keeps IPAA read-only on LookupObject
    // for all other callers while preventing (char)w->kind forwarding across SetRef; LTCG devirtualizes `s_lookup(o)` to
    // a direct `call LookupObject` and /OPT:REF strips `s_lookup` completely.
    static inline int* (*s_lookup)(ObjRef) = &LookupObject;
    explicit Wrapper(unsigned char* r) : Wrapper() { disp = r; SetRef(*(ObjRef*)(r + 0xc)); ++g_wrapperCount_2; }
    __declspec(nothrow) void SetRef(ObjRef o) { ref = o; typeRec = s_lookup(o); }
    // Round 223: byte alpha getter / setter on Wrapper (FramePass byte-identical: returning unsigned char from
    // `disp ? disp[0x2f] : 0` supplies the second register occupant before m->disp, placing m->disp in edx).
    unsigned char GetAlpha() const { return disp ? AsDisplay(disp)->alpha : 0; }
    short GetX() const { return !disp ? 0 : AsDisplay(disp)->x; }
    short GetY() const { return !disp ? 0 : AsDisplay(disp)->y; }
    void SetAlpha(unsigned char a) { if (disp) AsDisplay(disp)->alpha = a; }
};

struct Pt { int a, b; };

// Game name callback at DAT_1005bf28. Every call site in the original (NameOfOut 100034f0, FramePass x7) loads
// ecx = edx = the value of g_gameObjOn (DAT_1005bf74), pushes id then kind, and the callee cleans the stack:
// __fastcall with the game object passed as both register arguments.
using NameFn = const char* (__fastcall*)(void* obj, void* obj2, int kind, int id);
