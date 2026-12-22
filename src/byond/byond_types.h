// Typed views of internal BYOND / DreamSeeker runtime structures (32-bit x86).
// Field offsets and struct sizes follow the client's in-memory layout (BYOND build 1667+).
#pragma once

#include <cstddef>
#include <cstring>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4201) // nameless struct/union
#endif

// BYOND client id (DSStat/DungClient "Cid"): 8 bytes, kind in the low byte, id in the high dword.
struct Cid {
    char kind;
    int  id;
};
static_assert(sizeof(Cid) == 8, "Cid is 8 bytes");

// Highlight effect written to a display record's colorFx slot by FramePass.
struct ColorFx {
    unsigned char type;
    unsigned char state;
    int           kind;
    float         scale;
    char          pad0[0x18];
    unsigned      color;
    char          pad1[0x20];

    ColorFx(int k, float sc, unsigned c) {
        std::memset(this, 0, sizeof(*this));
        type = 3;
        state = 1;
        kind = k;
        scale = sc;
        color = c;
    }
};
static_assert(sizeof(ColorFx) == 0x48, "ColorFx size");

// 4x5 color matrix applied to LIGHTING planes.
struct ColorMatrix {
    float m[20];
};

// BYOND display record (0xd8 bytes per entry in ByondWorld::records).
struct ByondDisplayRec {
    unsigned char _pad00[0x0c];
    union {
        struct {
            int kind;           // +0x0c (Cid.kind: 1 = mob, 2 = obj)
            int id;             // +0x10 (Cid.id)
        };
        Cid ref;                // +0x0c the same 8 bytes as a by-value Cid
    };
    float         hp;           // +0x14
    unsigned char _pad18[0x0c];
    short         planeKind;    // +0x24 (2 = light mask, 4 = LIGHTING overlay)
    unsigned char _pad26[0x09];
    unsigned char alpha;        // +0x2f
    ColorFx*      colorFx;      // +0x30
    unsigned char _pad34[0x38];
    short         x;            // +0x6c
    short         y;            // +0x6e
    unsigned char _pad70[0x34];
    ColorMatrix*  colorMatrix;  // +0xa4
    unsigned char _padA8[0x06];
    short         firstObj;     // +0xae
    short         lastObj;      // +0xb0
    unsigned char _padB2[0x26];
};
static_assert(sizeof(ByondDisplayRec) == 0xd8, "ByondDisplayRec size");
static_assert(offsetof(ByondDisplayRec, hp) == 0x14, "ByondDisplayRec::hp");
static_assert(offsetof(ByondDisplayRec, planeKind) == 0x24, "ByondDisplayRec::planeKind");
static_assert(offsetof(ByondDisplayRec, alpha) == 0x2f, "ByondDisplayRec::alpha");
static_assert(offsetof(ByondDisplayRec, colorFx) == 0x30, "ByondDisplayRec::colorFx");
static_assert(offsetof(ByondDisplayRec, x) == 0x6c, "ByondDisplayRec::x");
static_assert(offsetof(ByondDisplayRec, y) == 0x6e, "ByondDisplayRec::y");
static_assert(offsetof(ByondDisplayRec, colorMatrix) == 0xa4, "ByondDisplayRec::colorMatrix");
static_assert(offsetof(ByondDisplayRec, firstObj) == 0xae, "ByondDisplayRec::firstObj");
static_assert(offsetof(ByondDisplayRec, lastObj) == 0xb0, "ByondDisplayRec::lastObj");

// BYOND world view header (at g_mapWorld).
struct ByondWorld {
    unsigned char    _pad00[0x04];
    ByondDisplayRec* records;       // +0x04
    unsigned short   planeCount;    // +0x08
};
static_assert(offsetof(ByondWorld, records) == 0x04, "ByondWorld::records");
static_assert(offsetof(ByondWorld, planeCount) == 0x08, "ByondWorld::planeCount");

// BYOND object record (entries of the mob / obj tables).
struct ByondObjRec {
    int _hdr;       // +0x00
    int typeIndex;  // +0x04 (index into the type table)
};

// BYOND type record (returned by TypeRecord / LookupObject).
struct ByondTypeRec {
    int           index;            // +0x00
    const char*   name;             // +0x04
    unsigned char _pad08[0x30];
    signed char   safeguardLevel;   // +0x38 (word 0x0e low byte)
    unsigned char _pad39[0x08];
    unsigned char safeguardFlags;   // +0x41 (bits 0x30)
    unsigned char _pad42[0x55];
    unsigned char minHealthLevel;   // +0x97 (< 10 restricted)
    unsigned char _pad98[0x10];
    int           lightMaskField;   // +0xa8 (word 0x2a, cleared for Light Mask)

    bool IsFlagged() const { return (safeguardFlags & 0x30) != 0; }
    bool HasLowHealth() const { return minHealthLevel < 10; }
};
static_assert(offsetof(ByondTypeRec, name) == 0x04, "ByondTypeRec::name");
static_assert(offsetof(ByondTypeRec, safeguardLevel) == 0x38, "ByondTypeRec::safeguardLevel");
static_assert(offsetof(ByondTypeRec, safeguardFlags) == 0x41, "ByondTypeRec::safeguardFlags");
static_assert(offsetof(ByondTypeRec, minHealthLevel) == 0x97, "ByondTypeRec::minHealthLevel");
static_assert(offsetof(ByondTypeRec, lightMaskField) == 0xa8, "ByondTypeRec::lightMaskField");

// BYOND game object (at *g_gameObjectRef).
struct ByondGameObj {
    unsigned char _pad000[0x21c];
    unsigned      sightFlags;       // +0x21c
    unsigned char _pad220;
    unsigned char lightLevel;       // +0x221 (100 / 'd' = fullbright)
    unsigned char safeguardLimit;   // +0x222

    unsigned char GetLight() const { return lightLevel; }
    void SetLight(unsigned char v) { lightLevel = v; }
};
static_assert(offsetof(ByondGameObj, sightFlags) == 0x21c, "ByondGameObj::sightFlags");
static_assert(offsetof(ByondGameObj, lightLevel) == 0x221, "ByondGameObj::lightLevel");
static_assert(offsetof(ByondGameObj, safeguardLimit) == 0x222, "ByondGameObj::safeguardLimit");

// DreamSeeker client viewport object (at g_gameClientPtr).
struct ByondClientView {
    unsigned char _pad000[0x200];
    int           viewportX;        // +0x200
    int           viewportY;        // +0x204
};
static_assert(offsetof(ByondClientView, viewportX) == 0x200, "ByondClientView::viewportX");
static_assert(offsetof(ByondClientView, viewportY) == 0x204, "ByondClientView::viewportY");

// Opaque click event tag used in DungClient::Gen*Command hook signatures.
struct ClickEvent;

// A Cid as two ints, as BYOND passes it in click records; also the selected target and friends-list entries.
struct ClickRef {
    union {
        struct {
            int kind;
            int id;
        };
        Cid ref;
        unsigned long long bits;
    };

    unsigned long long CidU64() const { return bits; }
};

// BYOND mouse/click callback parameters (ClickEvent*).
struct ByondClickParams {
    ClickRef      cid;              // +0x00
    unsigned char _pad08[0x0c];
    unsigned char mods;             // +0x14
    unsigned char _pad15[0x0b];
    short         x;                // +0x20
    short         y;                // +0x22
};
static_assert(offsetof(ByondClickParams, mods) == 0x14, "ByondClickParams::mods");
static_assert(offsetof(ByondClickParams, x) == 0x20, "ByondClickParams::x");
static_assert(offsetof(ByondClickParams, y) == 0x22, "ByondClickParams::y");

// Synthetic MouseParams record passed to BYOND's five click stages (0x44 bytes).
struct ClickRec {
    int           kind, id, paramType;
    short         mx, my;
    int           flags;
    unsigned char mods, pad15, stage, pad17;
    const char*   window;
    int           reserved1c;
    short         tileX, tileY, iconX, iconY, iconX2, iconY2, screenTileX, screenTileY, screenOffX, screenOffY;
    int           reserved34, reserved38, reserved3c, reserved40;
};
static_assert(sizeof(ClickRec) == 0x44, "ClickRec size");

inline ByondClickParams* AsClick(void* p) { return reinterpret_cast<ByondClickParams*>(p); }

using ClickFn = int(__fastcall*)(void*, void*, ClickEvent*);
using NameFn  = const char*(__fastcall*)(void* obj, void* obj2, int kind, int id);

#ifdef _MSC_VER
#pragma warning(pop)
#endif
