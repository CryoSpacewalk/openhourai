cmake_minimum_required(VERSION 3.20)
project(openhourai VERSION 4.15.1667 LANGUAGES C CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "openhourai targets 32-bit x86 Windows (use -A Win32 or an x86 MSVC toolchain).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Third-party static libraries ----
add_library(imgui STATIC
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_dx9.cpp
    third_party/imgui/backends/imgui_impl_win32.cpp
)
target_include_directories(imgui PUBLIC
    third_party/imgui
    third_party/imgui/backends
)
target_compile_definitions(imgui PUBLIC UNICODE _UNICODE)
if(MSVC)
    target_compile_options(imgui PRIVATE /W0 /MP /utf-8)
endif()

add_library(minhook STATIC
    third_party/minhook/src/buffer.c
    third_party/minhook/src/hook.c
    third_party/minhook/src/trampoline.c
    third_party/minhook/src/hde/hde32.c
)
target_include_directories(minhook PUBLIC third_party/minhook/include)
if(MSVC)
    target_compile_options(minhook PRIVATE /W0 /MP)
endif()

add_library(kiero STATIC
    third_party/kiero/kiero.cpp
)
target_include_directories(kiero PUBLIC third_party/kiero third_party)
target_compile_definitions(kiero PUBLIC UNICODE _UNICODE)
target_link_libraries(kiero PUBLIC minhook)
if(MSVC)
    target_compile_options(kiero PRIVATE /W0 /MP)
endif()

# ---- hourai.dll ----
add_library(hourai SHARED
    src/dllmain.cpp
    src/byond/offsets.cpp
    src/byond/wrapper.cpp
    src/core/config.cpp
    src/core/console.cpp
    src/core/hotkeys.cpp
    src/core/scan.cpp
    src/core/timers.cpp
    src/features/aimbot.cpp
    src/features/state.cpp
    src/hooks/hooks.cpp
    src/ui/menu.cpp
    src/ui/overlay.cpp
    src/hourai.rc
)

target_include_directories(hourai PRIVATE
    src
    third_party/detours/include
)
target_compile_definitions(hourai PRIVATE
    WIN32
    _WINDOWS
    _USRDLL
    _WINDLL
    UNICODE
    _UNICODE
)
target_link_libraries(hourai PRIVATE
    imgui
    kiero
    d3d9
    psapi
    dwmapi
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/detours/lib.X86/detours.lib"
)

if(MSVC)
    target_compile_options(hourai PRIVATE
        /W4
        /MP
        /sdl
        /utf-8
        /Z7
        $<$<CONFIG:Release>:/O2 /Oy- /GL>
    )
    target_link_options(hourai PRIVATE
        /DEBUG
        /MANIFEST:EMBED
        /MANIFESTUAC:NO
        /ignore:4099
        $<$<CONFIG:Release>:/OPT:REF /OPT:ICF /LTCG>
    )
endif()

set_target_properties(hourai PROPERTIES
    OUTPUT_NAME "hourai"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/out/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/out/$<CONFIG>"
    PDB_OUTPUT_DIRECTORY     "${CMAKE_CURRENT_SOURCE_DIR}/out/$<CONFIG>"
)
