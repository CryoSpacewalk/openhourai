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

- Visual Studio 2022 (or its Build Tools) with the x86 C++ toolset (`v143`), MSBuild, and a Windows 10/11 SDK.
- Optional: CMake 3.20+ if building via `CMakeLists.txt` / `CMakePresets.json`.

## Building

### MSBuild / `build.bat` (Recommended)

```bat
build.bat                 rem incremental Release|Win32 build -> out\Release\hourai.dll
build.bat Debug           rem incremental Debug|Win32 build   -> out\Debug\hourai.dll
build.bat Release rebuild rem full Release rebuild
build.bat clean           rem clean Release intermediates and output
```

`build.bat` locates `MSBuild.exe` automatically via `vswhere.exe` (or set `MSBUILD` to your `MSBuild.exe` path) and builds `hourai.vcxproj` incrementally with parallel compilation (`/m`) and PDB symbols. You can also open `hourai.sln` directly in Visual Studio 2022.

### CMake (Optional)

```bat
cmake --preset vs2022-x86
cmake --build --preset release
cmake --build --preset debug
```

### Rebuilding `detours.lib` (Optional)

A prebuilt `third_party\detours\lib.X86\detours.lib` (Microsoft Detours commit `24357c6`, x86 stock `nmake` build) is included for convenience. To rebuild it from `third_party\detours\src` with the default Windows SDK:

```bat
build_detours.bat
```

Optionally pass a Windows SDK `Include` root to build against specific headers. The included library was built with SDK `10.0.19041` headers, e.g. `build_detours.bat "C:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0"`.

## Project Layout

- `hourai.sln`, `hourai.vcxproj`, `CMakeLists.txt`, `CMakePresets.json`, `build.bat` — MSBuild and CMake build definitions (Win32 x86, C++20, Debug & Release)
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
