# openhourai

Byte-for-byte matching C++ decompilation of `hourai.dll` (**Hourai ver. 4.15.1667**, 32-bit x86, 386,560 bytes), reconstructed from clean native C++ source with **zero copied bytes** from the original binary and **zero code-generation scripts**.

When compiled with the matching MSVC toolset, `build.bat` reproduces the original DLL byte-for-byte across all 7 PE sections (`.text`, `.rdata`, `.data`, `.detourc`, `.detourd`, `.rsrc`, `.reloc`):

```text
SHA256 = 5D86590766FAAEBAA0EF472C43887E4D6092D235D55E323DD54E293AFC911ED6
Size   = 386,560 bytes
```

## The `bitperfect` branch

This branch is the **preserved bit-identical snapshot** of the reconstruction: built with the toolchain listed under
[Build Requirements](#build-requirements), `build.bat` produces a `hourai.dll` whose every byte, and so its SHA256 above,
equals the original release of Hourai ver. 4.15.1667. Nothing is patched in after compilation except the 8-byte PE link
timestamp, which MSVC has no switch to set (`tools/set_timestamp.py`).

- **Frozen on purpose.** Development continues on `master`, which is free to fix bugs, add features and restructure the
  code, and so no longer reproduces the original binary. `bitperfect` stays as the reference point: the source here keeps every construct the original bytes
  require, including the odd-looking but load-bearing ones (see
  [Exact-Match Notes](#exact-match-notes)).
- **Rule for this branch:** only commit changes that keep the exact SHA256 (for example documentation, or code edits
  verified by a rebuild). Anything that changes the output belongs on `master`.
- **Verify:** run `build.bat`, then compare the hash:

```bat
certutil -hashfile out\hourai.dll SHA256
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
  - Any recent Visual Studio 2022 x86 C++ toolset (`set NOMATCH=1` skips PE timestamp stamping)

## Building

```bat
build.bat
```

`build.bat` automatically locates Visual Studio via `vswhere.exe` (or set `VSDEVCMD` to your `VsDevCmd.bat` path). Output is written to `out\hourai.dll`.

Verify the exact SHA256:

```bat
certutil -hashfile out\hourai.dll SHA256
```

For a normal development build without PE timestamp stamping:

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
  - `hourai.cpp` — main translation unit directly `#include`ing 11 modular `src/*.inl` files in original definition order
  - `byond_types.h` — compile-time `static_assert`-verified BYOND/DreamSeeker runtime structs (`ByondDisplayRec`, `ByondWorld`, `ByondObjRec`, `ByondTypeRec`, `ByondGameObj`, `ByondClientView`, `ByondClickParams`)
  - `globals.h`, `wrapper.h`, `config.h`, `console.h`, `hotkeyrec.h`, `timers.h`, `scan.cpp`, `framework.h`, `pch.h`, `pch.cpp`, `hourai.rc`, `style_table.inc`
  - `cozette_font.inc` — the UI font: upstream CozetteVector (Cozette v.1.29.0) subset with fontTools `pyftsubset` to Dear ImGui's Cyrillic glyph ranges and embedded with ImGui's `binary_to_compressed_c -base85`; the exact commands and the upstream file's SHA256 are in its header
- `third_party/` — vendored libraries with upstream licenses:
  - **Dear ImGui** `1.84 WIP` (`f99fe72c4`, MIT)
  - **Kiero** `1.2.6` (MIT)
  - **MinHook** `1.3.3` (BSD-2-Clause)
  - **Microsoft Detours** `24357c6` (MIT)
  - **Cozette** font `v.1.29.0` (MIT; only its licence is stored here, the font itself is embedded in `src/cozette_font.inc`)
- `tools/set_timestamp.py` — pins `IMAGE_FILE_HEADER.TimeDateStamp` and the POGO `IMAGE_DEBUG_DIRECTORY.TimeDateStamp` to `0x6ACDBC39` (`2026-10-13 05:06:01 UTC`)

## Exact-Match Notes

All 764 functions compile as standard C/C++ with **zero assembly**, **zero `/d2:` compiler/linker flags**, **zero `__declspec(noinline)`**, **zero `__forceinline`**, **zero `alignas`**, **zero linker pragmas** and **zero `__declspec(selectany)`**. The author code needs no compiler-steering construct. One vendor edit reproduces the original's own ImGui copy:

Two C++17 `inline` variable edits in vendored Dear ImGui, 8 diff lines in all (`imgui.h` is unmodified upstream): `static` -> `inline` on `GImAllocatorUserData` (`third_party/imgui/imgui.cpp`), and in `third_party/imgui/imgui_demo.cpp` `MyItem::s_current_sort_specs` becomes an in-class `static inline` member (out-of-class definition and the surrounding anonymous namespace removed). The linker drops an unreferenced C++17 `inline` variable, but never a `static` that a live or address-taken function names, even when every read is optimized away; no compiler or linker setting changes that for upstream ImGui (`/Gw` also drops `.rdata` pointers the original keeps). So the original's ImGui copy carried an equivalent edit; this is the smallest ordinary C++ that reproduces it.

Constructs that look unusual but were shown to be the original author's structure (the compiler's inline-candidate lists or library selection prove them) include `ResolveTypeRecord` (a second copy of `LookupObject` that writes its result through an out pointer; the linker folds the two into one function, and the out-pointer form is what makes the `Wrapper` constructor re-read `kind` after the call), the `ByondGameObj::GetLight()`/`SetLight()` accessors (the main menu's fullbright block needs exactly four inline call sites), `ByondTypeRec::IsFlagged()`/`HasLowHealth()` (for the same reason: `CheckSafeguard` is inlined into the main menu), the single-call helpers in `Config::Load` and `SaveSafeguardVal` (including the two identical write-and-log helpers: the original's string order puts the messages at the call sites), the compile-time-disabled `ReverseCid` path (`kEnableCidReverser`), and the friends list as `std::vector<unsigned long long>`.
