LRESULT CALLBACK SubclassProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {   // FUN_10008210, 101 bytes (read fully)
    // Offsets in the binary are GImGui-relative (IO at ctx+8): +0xec/+0xf0 = io.MouseDown[5] (dword + byte),
    // +0x100 = io.KeysDown[512], +0xfc = io.KeyCtrl/KeyShift/KeyAlt/KeySuper (one dword store). switch -> sub 7 / sub 1.
    ImGuiIO& io = ImGui::GetIO();
    switch (msg) {
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        memset(io.MouseDown, 0, sizeof(io.MouseDown));
        memset(io.KeysDown, 0, sizeof(io.KeysDown));
        io.KeyCtrl = io.KeyShift = io.KeyAlt = io.KeySuper = false;
        break;
    }
    return CallWindowProcA(g_bOrigWndProc, h, msg, wp, lp);
}

// ---- 10008280 ------------------------------------------------------------------------------------------
HRESULT __stdcall hkReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    ImGui_ImplDX9_InvalidateDeviceObjects();                    // FUN_100360b0
    HRESULT hr = oReset(dev, pp);
    if (ImGui::GetCurrentContext() && ImGui::GetIO().BackendRendererUserData)
        ImGui_ImplDX9_CreateDeviceObjects();                    // FUN_10035ef0
    return hr;
}

Hotkey* FindBinding(WPARAM msg, const KBDLLHOOKSTRUCT* k) {
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        ImGuiIO& io = ImGui::GetIO();                // GImGui is loaded between the msg and vkCode tests
        if (k->vkCode) {
            char key[256];
            sprintf(key, "%d%d%d%d", k->vkCode, io.KeyShift, io.KeyCtrl, io.KeyAlt);
            if (gHotkeyMap.count(std::string(key)))   // 10010ad0 returns size_t (full-register test)
                return gHotkeyMap[std::string(key)];
        }
    }
    return nullptr;
}

static bool OurProcessHasFocus() {
    HWND fg = GetForegroundWindow();                 // called before pid = 0 is stored
    DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {      // FUN_10008460
    if (!OurProcessHasFocus()) return CallNextHookEx(nullptr, code, wp, lp);   // two separate tests and calls
    if (code != 0) return CallNextHookEx(nullptr, code, wp, lp);
    int r = ForwardToImGui(code, wp, (void*)lp, 1);
    if (!r && wp != WM_XBUTTONDOWN && wp != WM_XBUTTONUP) return DefWindowProcW(nullptr, 0, wp, lp);  // 0x20b/0x20c
    return 1;
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {   // FUN_10008500
    // Block order as laid out in the binary: code != 0 first, capture branch before the binding lookup.
    if (!OurProcessHasFocus()) { Log("%s [info] KBhook no window focus"); return CallNextHookEx(nullptr, code, wp, lp); }
    if (code != 0) {
        Log("%s [info] KBhook no action");
        return CallNextHookEx(nullptr, code, wp, lp);
    }
    int r = ForwardToImGui(code, wp, (void*)lp, 0);
    if (r) {
        auto* k = (KBDLLHOOKSTRUCT*)lp;
        if (g_bCapturingKey) {                       // DAT_1005be65: "Press a key..." capture
            // temporaries copied from gCaptureName (copy-ctor 10009830); count() 10010ad0 (size_t result) +
            // rvalue operator[] 1000e990; store vk at record +0x34, then reset the capture state (assign "", 0).
            DWORD vk = k->vkCode;
            if (vk) {
                if (gHotkeyMap.count(std::string(gCaptureName)))
                    gHotkeyMap[std::string(gCaptureName)]->vk_code = vk;
                g_bCapturingKey = false;
                gCaptureName = "";
                return 1;
            }
        } else {
            if (Hotkey* h = FindBinding(wp, k)) if (RunHotkey(*h)) return 1;
        }
        if (r == 2) return 1;                       // UI wants the keyboard: swallow
    }
    return DefWindowProcW(nullptr, 0, wp, lp);
}

// LAB_100086b0 (bytes read: push imm / call SetWindowsHookExA twice, then GetMessageW(0,0,0,0), return 1):
// installs the global low-level hooks (WH_MOUSE_LL=14 first, then WH_KEYBOARD_LL=13) for the hotkey/click
// capture and pumps one message call so the hooks stay serviced.
static DWORD WINAPI InputHookThread(LPVOID) {
    SetWindowsHookExA(WH_MOUSE_LL, MouseHook, GetModuleHandleW(nullptr), 0);
    SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardHook, GetModuleHandleW(nullptr), 0);
    GetMessageW(nullptr, nullptr, 0, 0);
    return 1;
}

// Signature from the call sites: a leading parameter that is never read (ecx left unset by both hooks), msg in edx,
// then data and the mouse flag on the stack; the result is tested as an int (test eax,eax).
int ForwardToImGui(int /*nCode, unused*/, unsigned msg, void* data, char isMouse) {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    HWND hwnd = (HWND)g_hwndGameVal;                   // read before the context test in the original
    if (!ctx) return 0;
    ImGuiIO& io = ImGui::GetIO();
    KBDLLHOOKSTRUCT* kb = (KBDLLHOOKSTRUCT*)data;   // fields re-read at every test in the original (no cached locals)
    MSLLHOOKSTRUCT* ms = (MSLLHOOKSTRUCT*)data;
    if (isMouse) {                    // mouse path first: cmp isMouse,0 / je <keyboard> in the original
        switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: {
            int b = 0;
            if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK) b = 1;
            if (msg == WM_MBUTTONDOWN || msg == WM_MBUTTONDBLCLK) b = 2;
            if (msg == WM_XBUTTONDOWN || msg == WM_XBUTTONDBLCLK) { g_mouse45Held = true; b = (HIWORD(ms->mouseData) != 1) + 3; }
            if (!ImGui::IsAnyMouseDown() && GetCapture() == nullptr) SetCapture(hwnd);
            io.MouseDown[b] = true;
            break;
        }
        case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: {
            int b = (msg == WM_RBUTTONUP) ? 1 : 0;
            if (msg == WM_MBUTTONUP) b = 2;
            else if (msg == WM_XBUTTONUP) { g_mouse45Held = false; b = (HIWORD(ms->mouseData) != 1) + 3; }
            io.MouseDown[b] = false;
            if (!ImGui::IsAnyMouseDown() && GetCapture() == hwnd) ReleaseCapture();
            // Round 111: the up case does its own capture test and return (the original places the shared test block
            // after the down case; with `break` here it went after this case).
            if (io.WantCaptureMouse && g_uiVisible) return 1;
            return 0;
        }
        case WM_MOUSEWHEEL:  io.MouseWheel  += (float)(short)HIWORD(ms->mouseData) / 120.0f; return 0;
        case WM_MOUSEHWHEEL: io.MouseWheelH += (float)(short)HIWORD(ms->mouseData) / 120.0f; return 0;
        default: return 0;
        }
        if (io.WantCaptureMouse && g_uiVisible) return 1;                              // io+0x354
    } else {
        bool down = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
        switch (msg) {
        case WM_KEYDOWN: case WM_SYSKEYDOWN: {
            if (kb->vkCode == VK_CONTROL || kb->vkCode == VK_SHIFT || kb->vkCode == VK_MENU) break;       // generic modifiers are ignored (return 0)
            if (kb->vkCode < 0x200) io.KeysDown[kb->vkCode] = down;
            if (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL) io.KeyCtrl  = down;
            if (kb->vkCode == VK_LSHIFT   || kb->vkCode == VK_RSHIFT)   io.KeyShift = down;
            if (kb->vkCode == VK_LMENU    || kb->vkCode == VK_RMENU)    io.KeyAlt   = down;
            BYTE ks[256];
            if (GetKeyboardState(ks)) {
                WCHAR out[12];                                                   // decompile: local_1c[12], ToUnicodeEx cch = 10
                int n = ToUnicodeEx(kb->vkCode, kb->scanCode, ks, out, 10, 2, GetKeyboardLayout(0));
                if (n)
                    for (int i = 0; i < 10; i++)                                   // Win32-backend WM_CHAR test
                        if (out[i] > 0 && out[i] < 0x10000) io.AddInputCharacterUTF16(out[i]);   // FUN_100156b0
            }
            if (!io.WantCaptureKeyboard) return 1;                                  // io+0x355
            if (!g_uiVisible) return 1;
            return 2;
        }
        case WM_KEYUP: case WM_SYSKEYUP: {
            if (kb->vkCode == VK_CONTROL || kb->vkCode == VK_SHIFT || kb->vkCode == VK_MENU) break;
            if (kb->vkCode < 0x200) io.KeysDown[kb->vkCode] = down;
            if (kb->vkCode == VK_CONTROL || kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL) io.KeyCtrl  = down;
            if (kb->vkCode == VK_SHIFT   || kb->vkCode == VK_LSHIFT   || kb->vkCode == VK_RSHIFT)   io.KeyShift = down;
            if (kb->vkCode == VK_MENU    || kb->vkCode == VK_LMENU    || kb->vkCode == VK_RMENU)    io.KeyAlt   = down;
            if (!io.WantCaptureKeyboard) return 1;
            return (g_uiVisible != 0) + 1;
        }
        case 8:                                                                   // WM_KILLFOCUS-style reset
            memset(io.KeysDown, 0, sizeof io.KeysDown);
            io.KeyCtrl = io.KeyShift = io.KeyAlt = io.KeySuper = false;           // one dword store at io+0xf4
            return 1;
        }
        return 0;
    }
    return 0;
}

HRESULT __stdcall hkPresent(IDirect3DDevice9* dev, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    static bool g_first = true;                                            // DAT_1005b958 (starts true)
    if (g_first) {
        g_first = false;
        D3DDEVICE_CREATION_PARAMETERS cp; dev->GetCreationParameters(&cp);       // vtable +0x24
        // Round 111: no hwnd local: the original re-reads cp.hFocusWindow at each use, which leaves esi free for the
        // cached malloc import (`call esi`, one relocation instead of two).
        g_bOrigWndProc = (WNDPROC)SetWindowLongW(cp.hFocusWindow, GWL_WNDPROC, (LONG)SubclassProc);
        g_hwndGameVal = cp.hFocusWindow;
        CreateThread(nullptr, 0, InputHookThread, nullptr, 0, nullptr);
        ImGui::CreateContext();                                 // malloc(0x3d98) + FUN_10013e50 + FUN_10019e20
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;                               // GImGui+0x20 = io+0x18 stored 0 right after CreateContext
        ImGui_ImplWin32_Init(cp.hFocusWindow);                             // inlined: QPC freq/counter, key map (VK table), XInput load
        //   XInput DLL search order: xinput1_4, xinput1_3, xinput9_1_0, xinput1_2, xinput1_1
        //   BackendPlatformName "imgui_impl_win32", flags |= HasMouseCursors|HasSetMousePos(6)
        ImGui_ImplDX9_Init(dev);                                // BackendRendererName "imgui_impl_dx9", flags |= 8
        // (no explicit AddRef: the single vtable+4 call in the binary is ImGui_ImplDX9_Init's own pd3dDevice->AddRef())
        // 10008e96..10008f2a (read from the disassembly; ctx = GImGui, Style at ctx+0x1518):
        //   ctx+0x1524 Style.WindowRounding = 5.3f (0x40a9999a), ctx+0x1558 FrameRounding = 0, ctx+0x158c ScrollbarRounding = 0;
        //   ImFontConfig ctor inlined (memset 0x78, FontDataOwnedByAtlas, GlyphMaxAdvanceX=FLT_MAX,
        //   RasterizerMultiply=1, EllipsisChar=0xffff) with OversampleH=OversampleV=1, PixelSnapH=true;
        //   FUN_10031c40 = ImFontAtlas::AddFontFromMemoryCompressedBase85TTF(&DAT_1004c230, 13.0f (0x10056c74), &cfg,
        //   0x10056830 = the static GetGlyphRangesCyrillic() table). IniFilename is cleared (no imgui.ini); LogFilename default.
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 5.3f;
        style.FrameRounding = 0.0f;
        style.ScrollbarRounding = 0.0f;
        ImFontConfig cfg;
        cfg.OversampleH = cfg.OversampleV = 1;                 // round 113: ImGui's own idiom; V is stored first, as the original
        cfg.PixelSnapH = true;
        io.Fonts->AddFontFromMemoryCompressedBase85TTF(cozette_compressed_data_base85, 13.0f, &cfg,
                                                       io.Fonts->GetGlyphRangesCyrillic());
    }

    {   // 10008f2f..100094f2: the whole colour table, rewritten every frame, in the binary's store order (bit-exact).
#include "style_table.inc"
    }
    // Round 125: WindowRounding = 0 in both branches (every frame); the compiler hoists the common store below the
    // g_uiVisible test, the original's order (10009503). One store before the if put it above the test.
    if (g_uiVisible) {
        ImGui::GetStyle().WindowRounding = 0.0f;
        dev->BeginScene();                                      // vtable +0xa4
        if (!ImGui::GetIO().BackendRendererUserData) { /* not expected */ }
        ImGui_ImplDX9_NewFrame();                               // FUN_100364d0 (creates device objects if missing)
        // mouse position correction: subtract the client's viewport origin (client +0x200/+0x204)
        ImGui_ImplWin32_NewFrame();                             // inlined; then:
        ImGuiIO& fio = ImGui::GetIO();                           // GImGui loaded before the client-object test
        if (g_theGameClientObj) {
            fio.MousePos.x -= (float)AsClientView(g_theGameClientObj)->viewportX;
            fio.MousePos.y -= (float)AsClientView(g_theGameClientObj)->viewportY;
        }
        ImGui::NewFrame();                                      // FUN_10018b50
        DrawMainMenu();                                         // FUN_1000cb60 (also draws console/mobs list/hotkey editor windows)
        ImGui::EndFrame();                                      // FUN_1001a470
        ImGui::Render();                                        // FUN_1001a770
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());     // FUN_10035a70(drawdata)
        dev->EndScene();                                        // vtable +0xa8
    } else {
        ImGui::GetStyle().WindowRounding = 0.0f;
    }
    return oPresent(dev, a, b, w, r);                           // (*DAT_1005c234)
}

// ---- 10009600: UI thread ---------------------------------------------------------------------------------
// cdecl, not WINAPI: the original ends in a plain `ret` (cast to LPTHREAD_START_ROUTINE at both CreateThread sites).
DWORD UiThread(LPVOID) {
    Log("%s Created UI thread");
    if (g_uiAutoStart) Sleep(8000);                             // fall-through block in the binary
    else               MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);
    MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);   // (as decompiled: shown again)
    // kiero::init(RenderType::D3D9): any status except AlreadyInitializedError(-4) -> "uierror" and retry
    int st = kiero::init(kiero::RenderType::D3D9);
    while (st != 0) {
        if (st == -4) return 1;                                 // already initialised
        MessageBoxA(nullptr, "uierror", "uierror", 0);
        MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);
        st = kiero::init(kiero::RenderType::D3D9);
    }
    if (true /* Kiero's internal "initialised" flag, DAT_1005c258 */) {
        kiero::bind(16, (void**)&oReset,   hkReset);            // method table +0x40; failure -> FUN_10043cf0 (cleanup)
        kiero::bind(17, (void**)&oPresent, hkPresent);          // method table +0x44
    }
    return 1;
}

// ---- neutral globals (moved from build/author_link/glue.cpp), in the original's initializer order -----------------
#include <string>
#include <vector>
#include "config.h"
#include "timers.h"

Config g_bCfg;            // 0x1005b700, init 0x100015c0 (.CRT$XCU entry 39)
RollingAvg g_curMmiTimer;   // 0x1005c1a0, init 0x10001640 (entry 40)
RollingAvg s_stTimer;    // 0x1005bf30, init 0x10001680 (entry 41)
long long fcc;         // 0x1005be58 (no initializer; debug "fcc" counter)
// FUN_100016c0 (entry 42, atexit dtor FUN_10049b50): 11 std::string temporaries -> vector at 0x1005beec.
// No reader exists in the binary (only the initializer and the destructor reference it). Strings verbatim from .rdata.
std::vector<std::string> g_slogans4 = {
    "PUNCH NAZIS !", "Trans rights are human rights !", "All Cops Are Bastards", "FREE PALESTINE!",
    "Black Lives Matter!", "FIGHT FASCISM!", "Trump is a felon", "Protect trans kids", "Goodnight Alt-Right",
    "Fuck Trump Fuck Elon Fuck MAGA ", "Love is Love",
};
// FUN_10001c20 (entry 43): DAT_1005bf50 -> a heap 4x5 colour matrix (BYOND `color` list order: rr rg rb ra, gr .. ga, br .. ba,
// ar .. aa, then the constant row), stored into "LIGHTING" planes' display +0xa4 by FramePass: rgb' = 1 - 0.5*rgb, alpha 1.
struct ColorMatrix { float m[20]; };
ColorMatrix* g_lightingValue_ = new ColorMatrix{ { -0.5f, 0, 0, 0,  0, -0.5f, 0, 0,  0, 0, -0.5f, 0,  0, 0, 0, 0,  1, 1, 1, 1 } };
