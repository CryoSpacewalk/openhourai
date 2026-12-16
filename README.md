# openhourai

Byte-for-byte matching C++ decompilation of `hourai.dll` (**Hourai ver. 4.15.1667**, 32-bit x86, 386,560 bytes), reconstructed from clean native C++ source with **zero copied bytes** from the original binary and **zero code-generation scripts**.

When compiled with the matching MSVC toolset, `build.bat` reproduces the original DLL byte-for-byte across all 7 PE sections (`.text`, `.rdata`, `.data`, `.detourc`, `.detourd`, `.rsrc`, `.reloc`):

```text
SHA256 = 5D86590766FAAEBAA0EF472C43887E4D6092D235D55E323DD54E293AFC911ED6
Size   = 386,560 bytes
```

## Supported BYOND Version

- **BYOND 516.1667 or newer** (32-bit x86 `dreamseeker.exe` + `byondcore.dll`, Direct3D 9 renderer)
- On injection, `InitThread` (`src/src/dllmain.inl`) queries `ByondLib::GetByondBuild()` and enforces **`build >= 1667`** (`0x683`). Older BYOND builds (such as 515.x or 516 builds `< 1667`) are rejected with `"Offsets invalid for your build, use 1667 or newer"`.
- Runtime compatibility on newer BYOND 516+ builds depends on:
  1. All **11 signature patterns** in `FindOffsets()` (`src/src/objects_offsets.inl`) matching `byondcore.dll` and `dreamseeker.exe`.
  2. BYOND's internal struct layouts (`src/byond_types.h` — `ByondDisplayRec` size `0xd8`, `ByondWorld`, `ByondTypeRec`, `ByondGameObj`, `ByondClientView`, `ByondClickParams`) remaining compatible.
  3. Exported C++ symbols in `byondcore.dll` (`ByondLib::GetByondBuild`, `DungClient::GetCidName`, `DungClient::GenMouse*Command`, `DSStat::GetDefaultStatCid`, `md5`, etc.) remaining unchanged.
- Originally tested by the author against SS13 codebases including Colonial Marines, Monkeystation, and Aurora (per the in-menu Help text).

## Build Requirements

- **For an exact byte-for-byte SHA256 match:**
  - Visual Studio 2022 `17.9.3` / MSVC toolset `14.39.33522` (`-vcvars_ver=14.39`)
  - Windows SDK `10.0.22621.0`
  - Python 3 (only for `tools/set_timestamp.py`, which sets the 8-byte PE link timestamp `0x6ACDBC39`)
- **For custom / non-matching development builds:**
  - Any recent Visual Studio 2022 x86 C++ toolset (`set NOMATCH=1` skips `inline_decisions.txt` and timestamp stamping)

## Building

```bat
build.bat
```

`build.bat` automatically locates Visual Studio via `vswhere.exe` (or set `VSDEVCMD` to your `VsDevCmd.bat` path). Output is written to `out\hourai.dll`.

Verify the exact SHA256:

```bat
certutil -hashfile out\hourai.dll SHA256
```

For a normal development build without matching-only pins or timestamp stamping:

```bat
set NOMATCH=1
build.bat
```

### Rebuilding `detours.lib` (Optional)

A prebuilt `third_party\detours\lib.X86\detours.lib` (Microsoft Detours commit `24357c6`, x86 stock `nmake` build) is included for convenience. To rebuild it from `third_party\detours\src` with exact `.rdata` ordering, pass Windows SDK `10.0.19041` headers (e.g. from the `Microsoft.Windows.SDK.CPP` NuGet package — SDK `10.0.22621` headers swap `_DETOUR_EXE_RESTORE_GUID` and `"!"` in `.rdata`):

```bat
build_detours.bat "C:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0"
```

## Project Layout

- `src/` — native C++ author source:
  - `hourai.cpp` — main translation unit directly `#include`ing 12 modular `src/*.inl` files in original definition order
  - `byond_types.h` — compile-time `static_assert`-verified BYOND/DreamSeeker runtime structs (`ByondDisplayRec`, `ByondWorld`, `ByondTypeRec`, `ByondGameObj`, `ByondClientView`, `ByondClickParams`)
  - `wrapper.h`, `config.h`, `console.h`, `hotkeyrec.h`, `timers.h`, `scan.cpp`, `framework.h`, `pch.h`, `pch.cpp`, `hourai.rc`, `inline_decisions.txt`
- `third_party/` — vendored libraries with upstream licenses:
  - **Dear ImGui** `1.84 WIP` (`f99fe72c4`, MIT)
  - **Kiero** `1.2.6` (MIT)
  - **MinHook** `1.3.3` (BSD-2-Clause)
  - **Microsoft Detours** `24357c6` (MIT)
- `tools/set_timestamp.py` — pins `IMAGE_FILE_HEADER.TimeDateStamp` and the POGO `IMAGE_DEBUG_DIRECTORY.TimeDateStamp` to `0x6ACDBC39` (`2026-10-13 05:06:01 UTC`)

## Exact-Match Notes

All 764 functions compile cleanly as standard C/C++ with zero assembly, zero `__forceinline`, zero linker pragmas, and zero `__declspec(selectany)` in author code. Six localized compiler-matching items are kept solely to preserve the exact SHA256 under MSVC `14.39.33522`:

1. `src/inline_decisions.txt` (`/d2:-InlineDecisions:`) — pins 4 LTCG inline decisions across 2 functions (`Config::Load` ×2 `~basic_string()`, `DrawMainMenu` ×1 `~basic_string()` and ×1 `-LookupObject`).
2. `__declspec(noinline)` on `SafeguardAllows` (`src/src/aimbot_world.inl`).
3. `Wrapper::s_lookup` + `__declspec(nothrow)` on `Wrapper::SetRef` (`src/wrapper.h`) — devirtualized to a direct call and stripped by `/OPT:REF`, preserving exact IPAA behavior in `BuildFrameObjects`.
4. `UnusedDebugRefs` (`src/hourai.cpp`) — uncalled helper stripped by `/OPT:REF` (0 emitted bytes) preserving LTCG address-exposed / Rich import metadata from dead code in the original TU.
5. `alignas(8)` on `g_hwndGameVal` (`src/src/preamble_hooks.inl`) — reproduces a 4-byte `.bss` alignment gap at `0x1005be94`.
6. Two `__declspec(selectany)` lines in vendored ImGui (`GImAllocatorUserData` in `third_party/imgui/imgui.cpp` and `g_hourai_sort_specs` in `third_party/imgui/imgui_demo.cpp`) so `/OPT:REF` drops those two unread `.bss` slots.
