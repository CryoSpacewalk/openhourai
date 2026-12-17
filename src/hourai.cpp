// hourai.dll — main author translation unit.
//
// MSVC LTCG emits non-inlined functions in definition order and merges .rdata literals in
// lexical first-occurrence order; the include order below matches the original single-TU layout.

#include <math.h>
#include "imgui_demo.cpp"
#include <cstdio>
#include "console.h"
#include <vector>
#include <windows.h>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include "timers.h"
#include <unordered_map>
#include "wrapper.h"
extern template class std::vector<Wrapper*>;
#include "config.h"
#include <random>
#include <d3d9.h>
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_dx9.h"
#include "kiero.h"
#include "cozette_font.inc"

#include "globals.h"

#include "src/console_ui.inl"
#include "src/objects_offsets.inl"
#include "src/config_impl.inl"
#include "src/hotkey_editor.inl"
#include "src/input_dx9.inl"

#include <unordered_set>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <psapi.h>
#include <detours.h>

#include "src/state_globals.inl"
#include "src/aimbot_world.inl"
#include "src/hooks.inl"
#include <bitset>
#include "src/hotkeys_config.inl"
#include "src/menu.inl"
#include "src/dllmain.inl"
