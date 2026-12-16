// hourai.dll — main author translation unit.
//
// MSVC LTCG emits non-inlined functions in definition order and merges .rdata literals in
// lexical first-occurrence order; the #include order below matches the original single-TU layout.
// No code generation or TU-splicing step is required.

#include <math.h>
#include "imgui_demo.cpp"
#include <cstdio>
#include "console.h"
#include <vector>
#include "linkage.inc"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

#include "src/preamble_core.inl"
#include "src/console_ui.inl"
#include "src/objects_offsets.inl"
#include "src/config_impl.inl"
#include "src/hotkey_editor.inl"
#include "src/input_dx9.inl"
#include "src/preamble_hooks.inl"
#include "src/aimbot_world.inl"
#include "src/hooks.inl"
#include "src/hotkeys_config.inl"
#include "src/menu.inl"
#include "src/dllmain.inl"

// Uncalled TU-local helper preserving LTCG whole-program metadata present in the original binary:
// - 1 dropped USER32 import (Rich import-ref count 281 vs 280 live imports),
// - address-exposed flags on g_sightState (SightToggle case-3 store order) and g_uiVisible (hkPresent),
// - address-exposed flag on g_cidTable5 (keeps the 32-bit CRC table in .data at 0x1005b0b0 without /INCLUDE).
// Eliminated completely by /OPT:REF; emits zero code, data, or live imports.
extern unsigned int g_cidTable5[256];
void UnusedDebugRefs(void** out) {
    if (GetKeyState(0)) {
        out[0] = &g_sightState;
        out[1] = &g_uiVisible;
        out[2] = g_cidTable5;
    }
}
