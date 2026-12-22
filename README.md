# openhourai

C++ source of `hourai.dll` (**Hourai ver. 4.15.1667**, 32-bit x86), reconstructed from the original release as clean native C++ with **zero copied bytes** from the original binary and **zero code-generation scripts**.

## Branches

- **`master`** (this branch) — where development continues: bug fixes, new features and restructuring. Its output is
  **not** byte-identical to the original release, and it will keep diverging.
- **[`bitperfect`](https://github.com/CryoSpacewalk/openhourai/tree/bitperfect)** — the preserved snapshot that compiles to a bit-identical copy of the
  original `hourai.dll` with the toolchain listed there (SHA256
  `5D86590766FAAEBAA0EF472C43887E4D6092D235D55E323DD54E293AFC911ED6`, 386,560 bytes). Use it as the reference
  whenever you need to know what the original did.

`master` no longer pins the PE link timestamp to the original's value, so every build carries its own link time.

## Supported BYOND Version

- **BYOND 516.1667 or newer** (32-bit x86 `dreamseeker.exe` + `byondcore.dll`, Direct3D 9 renderer)
- On injection, `InitThread` (`src/dllmain.cpp`) queries `ByondLib::GetByondBuild()` and enforces **`build >= 1667`** (`0x683`). Older BYOND builds (such as 515.x or 516 builds `< 1667`) are rejected with `"Offsets invalid for your build, use 1667 or newer"`.
- Runtime compatibility on newer BYOND 516+ builds depends on:
  1. All **11 signature patterns** in `FindOffsets()` (`src/byond/offsets.cpp`) matching `byondcore.dll` and `dreamseeker.exe`.
  2. BYOND's internal struct layouts (`src/byond/byond_types.h` — `ByondDisplayRec` size `0xd8`, `ByondWorld`, `ByondTypeRec`, `ByondGameObj`, `ByondClientView`, `ByondClickParams`) remaining compatible.
  3. Exported C++ symbols in `byondcore.dll` (`ByondLib::GetByondBuild`, `DungClient::GetCidName`, `DungClient::GenMouse*Command`, `DSStat::GetDefaultStatCid`, `md5`, etc.) remaining unchanged.
- Originally tested by the author against SS13 codebases including Colonial Marines, Monkeystation, and Aurora (per the in-menu Help text).

## Build Requirements

- Visual Studio 2022 (or its Build Tools) with the x86 C++ toolset and a Windows 10/11 SDK. Any recent version works;
  `build.bat` uses the newest installed toolset. (The exact toolchain of the original release, MSVC `14.39` with SDK
  `10.0.22621.0`, only matters for reproducing it from the `bitperfect` branch.)

## Building

```bat
build.bat
```

`build.bat` automatically locates Visual Studio via `vswhere.exe` (or set `VSDEVCMD` to your `VsDevCmd.bat` path). Output is written to `out\hourai.dll`.

### Rebuilding `detours.lib` (Optional)

A prebuilt `third_party\detours\lib.X86\detours.lib` (Microsoft Detours commit `24357c6`, x86 stock `nmake` build) is included for convenience. To rebuild it from `third_party\detours\src` with the default Windows SDK:

```bat
build_detours.bat
```

Optionally pass a Windows SDK `Include` root to build against specific headers. The included library was built with SDK
`10.0.19041` headers, e.g. `build_detours.bat "C:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0"`.

## Project Layout

- `src/` — modular native C++ source:
  - `dllmain.cpp`, `hourai.rc` — DLL entry point, bootstrap thread, and version resource
  - `byond/` — `byond_types.h` (`static_assert`-verified BYOND/DreamSeeker runtime structs), `offsets.{h,cpp}` (signature scanning, exports, object/type lookup), `wrapper.{h,cpp}`
  - `core/` — `scan.{h,cpp}` (pattern scanner), `config.{h,cpp}` (INI config & migration), `console.{h,cpp}` (ImGui log console), `hotkeys.{h,cpp}` (hotkey persistence, editor, dispatch), `timers.{h,cpp}`
  - `features/` — `state.{h,cpp}` (shared toggles, world caches, fullbright/sight helpers, CID tables), `aimbot.{h,cpp}` (safeguard, click redirection, per-frame world pass)
  - `hooks/` — `hooks.{h,cpp}` (BYOND / DreamSeeker Detours hooks)
  - `ui/` — `overlay.{h,cpp}` (Kiero/D3D9 `Present`/`Reset` hooks, Win32 input hooks, ImGui lifecycle & theme), `menu.{h,cpp}` (main menu, mobs/friends panel, help dialog), `cozette_font.inc` (embedded CozetteVector v1.29.0 font)
- `third_party/` — vendored libraries with upstream licenses:
  - **Dear ImGui** `1.84 WIP` (`f99fe72c4`, MIT)
  - **Kiero** `1.2.6` (MIT)
  - **MinHook** `1.3.3` (BSD-2-Clause)
  - **Microsoft Detours** `24357c6` (MIT)
  - **Cozette** font `v.1.29.0` (MIT; only its licence is stored here, the font itself is embedded in `src/ui/cozette_font.inc`)

## Notes from the Exact Match

These notes describe the source as it stood when it matched the original byte for byte (kept on `bitperfect`). On
`master` the constructs below are no longer load-bearing and may be simplified freely.

All 764 functions compile as standard C/C++ with **zero assembly**, **zero `/d2:` compiler/linker flags**, **zero `__declspec(noinline)`**, **zero `__forceinline`**, **zero `alignas`**, **zero linker pragmas** and **zero `__declspec(selectany)`**. The author code needs no compiler-steering construct. One vendor edit reproduces the original's own ImGui copy:

Two C++17 `inline` variable edits in vendored Dear ImGui, 8 diff lines in all (`imgui.h` is unmodified upstream): `static` -> `inline` on `GImAllocatorUserData` (`third_party/imgui/imgui.cpp`), and in `third_party/imgui/imgui_demo.cpp` `MyItem::s_current_sort_specs` becomes an in-class `static inline` member (out-of-class definition and the surrounding anonymous namespace removed). The linker drops an unreferenced C++17 `inline` variable, but never a `static` that a live or address-taken function names, even when every read is optimized away; no compiler or linker setting changes that for upstream ImGui (`/Gw` also drops `.rdata` pointers the original keeps). So the original's ImGui copy carried an equivalent edit; this is the smallest ordinary C++ that reproduces it.

Constructs that look unusual but were shown to be the original author's structure (the compiler's inline-candidate lists or library selection prove them) include `ResolveTypeRecord` (a second copy of `LookupObject` that writes its result through an out pointer; the linker folds the two into one function, and the out-pointer form is what makes the `Wrapper` constructor re-read `kind` after the call), the `ByondGameObj::GetLight()`/`SetLight()` accessors (the main menu's fullbright block needs exactly four inline call sites), `ByondTypeRec::IsFlagged()`/`HasLowHealth()` (for the same reason: `CheckSafeguard` is inlined into the main menu), the single-call helpers in `Config::Load` and `SaveSafeguardVal` (including the two identical write-and-log helpers: the original's string order puts the messages at the call sites), the compile-time-disabled `ReverseCid` path (`kEnableCidReverser`), and the friends list as `std::vector<unsigned long long>`.
