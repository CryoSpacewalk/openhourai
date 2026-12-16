// Round 66: linkage of author globals, chosen to match the original's .data/.bss layout (tools/data_order/README.md).
// Defined first in the TU so the later `extern` declarations in the modules refer to these definitions.
#include <windows.h>
// Internal linkage: these sit in the original's .bss tail (author statics, after the dynamic-init block).
static bool g_mouse45Held;          // DAT_1005c1e0 (XBUTTON1/2 currently held)
static WNDPROC g_bOrigWndProc;       // DAT_1005c1cc
// Internal linkage with an initial value: first in the original's .data static group (0x1005b6c4), before the
// destructor objects gCaptureName / g_unusedString / g_bCfg.
static bool g_uiVisible = true;     // DAT_1005b6c4
// Extern linkage (the original's extern zero-init block); defined here because hotkeys.cpp's preamble is emitted twice.
unsigned g_theSightCur, g_sightSavedFlag;  // DAT_1005be60, DAT_1005bed0
