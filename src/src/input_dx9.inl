typedef HRESULT(__stdcall* Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
typedef HRESULT(__stdcall* Present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
static Reset_t   oReset;
static Present_t oPresent;
static bool      g_mouse45Held;
static WNDPROC   g_bOrigWndProc;
static bool      g_uiVisible = true;

LRESULT CALLBACK SubclassProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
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

HRESULT __stdcall hkReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = oReset(dev, pp);
    if (ImGui::GetCurrentContext() && ImGui::GetIO().BackendRendererUserData)
        ImGui_ImplDX9_CreateDeviceObjects();
    return hr;
}

Hotkey* FindBinding(WPARAM msg, const KBDLLHOOKSTRUCT* k) {
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        ImGuiIO& io = ImGui::GetIO();
        if (k->vkCode) {
            char key[256];
            sprintf(key, "%d%d%d%d", k->vkCode, io.KeyShift, io.KeyCtrl, io.KeyAlt);
            if (gHotkeyMap.count(std::string(key)))
                return gHotkeyMap[std::string(key)];
        }
    }
    return nullptr;
}

static bool OurProcessHasFocus() {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (!OurProcessHasFocus()) return CallNextHookEx(nullptr, code, wp, lp);
    if (code != 0) return CallNextHookEx(nullptr, code, wp, lp);
    int r = ForwardToImGui(code, wp, (void*)lp, 1);
    if (!r && wp != WM_XBUTTONDOWN && wp != WM_XBUTTONUP) return DefWindowProcW(nullptr, 0, wp, lp);
    return 1;
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (!OurProcessHasFocus()) { Log("%s [info] KBhook no window focus"); return CallNextHookEx(nullptr, code, wp, lp); }
    if (code != 0) {
        Log("%s [info] KBhook no action");
        return CallNextHookEx(nullptr, code, wp, lp);
    }
    int r = ForwardToImGui(code, wp, (void*)lp, 0);
    if (r) {
        auto* k = (KBDLLHOOKSTRUCT*)lp;
        if (g_recordingKey) {
            DWORD vk = k->vkCode;
            if (vk) {
                if (gHotkeyMap.count(std::string(g_captureKeyName)))
                    gHotkeyMap[std::string(g_captureKeyName)]->vk_code = vk;
                g_recordingKey = false;
                g_captureKeyName = "";
                return 1;
            }
        } else {
            if (Hotkey* h = FindBinding(wp, k)) if (RunHotkey(*h)) return 1;
        }
        if (r == 2) return 1;
    }
    return DefWindowProcW(nullptr, 0, wp, lp);
}

static DWORD WINAPI InputHookThread(LPVOID) {
    SetWindowsHookExA(WH_MOUSE_LL, MouseHook, GetModuleHandleW(nullptr), 0);
    SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardHook, GetModuleHandleW(nullptr), 0);
    GetMessageW(nullptr, nullptr, 0, 0);
    return 1;
}

int ForwardToImGui(int /*nCode*/, unsigned msg, void* data, char isMouse) {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    HWND hwnd = (HWND)g_clientWindowMain;
    if (!ctx) return 0;
    ImGuiIO& io = ImGui::GetIO();
    KBDLLHOOKSTRUCT* kb = (KBDLLHOOKSTRUCT*)data;
    MSLLHOOKSTRUCT* ms = (MSLLHOOKSTRUCT*)data;
    if (isMouse) {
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
            if (io.WantCaptureMouse && g_uiVisible) return 1;
            return 0;
        }
        case WM_MOUSEWHEEL:  io.MouseWheel  += (float)(short)HIWORD(ms->mouseData) / 120.0f; return 0;
        case WM_MOUSEHWHEEL: io.MouseWheelH += (float)(short)HIWORD(ms->mouseData) / 120.0f; return 0;
        default: return 0;
        }
        if (io.WantCaptureMouse && g_uiVisible) return 1;
    } else {
        bool down = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
        switch (msg) {
        case WM_KEYDOWN: case WM_SYSKEYDOWN: {
            if (kb->vkCode == VK_CONTROL || kb->vkCode == VK_SHIFT || kb->vkCode == VK_MENU) break;
            if (kb->vkCode < 0x200) io.KeysDown[kb->vkCode] = down;
            if (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL) io.KeyCtrl  = down;
            if (kb->vkCode == VK_LSHIFT   || kb->vkCode == VK_RSHIFT)   io.KeyShift = down;
            if (kb->vkCode == VK_LMENU    || kb->vkCode == VK_RMENU)    io.KeyAlt   = down;
            BYTE ks[256];
            if (GetKeyboardState(ks)) {
                WCHAR out[12];
                int n = ToUnicodeEx(kb->vkCode, kb->scanCode, ks, out, 10, 2, GetKeyboardLayout(0));
                if (n)
                    for (int i = 0; i < 10; i++)
                        if (out[i] > 0 && out[i] < 0x10000) io.AddInputCharacterUTF16(out[i]);
            }
            if (!io.WantCaptureKeyboard) return 1;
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
        case WM_KILLFOCUS:
            memset(io.KeysDown, 0, sizeof io.KeysDown);
            io.KeyCtrl = io.KeyShift = io.KeyAlt = io.KeySuper = false;
            return 1;
        }
        return 0;
    }
    return 0;
}

HRESULT __stdcall hkPresent(IDirect3DDevice9* dev, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    static bool g_first = true;
    if (g_first) {
        g_first = false;
        D3DDEVICE_CREATION_PARAMETERS cp; dev->GetCreationParameters(&cp);
        g_bOrigWndProc = (WNDPROC)SetWindowLongW(cp.hFocusWindow, GWL_WNDPROC, (LONG)SubclassProc);
        g_clientWindowMain = cp.hFocusWindow;
        CreateThread(nullptr, 0, InputHookThread, nullptr, 0, nullptr);
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        ImGui_ImplWin32_Init(cp.hFocusWindow);
        ImGui_ImplDX9_Init(dev);
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 5.3f;
        style.FrameRounding = 0.0f;
        style.ScrollbarRounding = 0.0f;
        ImFontConfig cfg;
        cfg.OversampleH = cfg.OversampleV = 1;
        cfg.PixelSnapH = true;
        io.Fonts->AddFontFromMemoryCompressedBase85TTF(cozette_compressed_data_base85, 13.0f, &cfg,
                                                       io.Fonts->GetGlyphRangesCyrillic());
    }

    {
#include "style_table.inc"
    }
    if (g_uiVisible) {
        ImGui::GetStyle().WindowRounding = 0.0f;
        dev->BeginScene();
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGuiIO& fio = ImGui::GetIO();
        if (g_gameClientPtr) {
            fio.MousePos.x -= (float)AsClientView(g_gameClientPtr)->viewportX;
            fio.MousePos.y -= (float)AsClientView(g_gameClientPtr)->viewportY;
        }
        ImGui::NewFrame();
        DrawMainMenu();
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        dev->EndScene();
    } else {
        ImGui::GetStyle().WindowRounding = 0.0f;
    }
    return oPresent(dev, a, b, w, r);
}

// cdecl to match original binary; duplicate MessageBoxA is also original.
DWORD UiThread(LPVOID) {
    Log("%s Created UI thread");
    if (g_uiAutoStart) Sleep(8000);
    else               MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);
    MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);
    kiero::Status::Enum st = kiero::init(kiero::RenderType::D3D9);
    while (st != kiero::Status::Success) {
        if (st == kiero::Status::AlreadyInitializedError) return 1;
        MessageBoxA(nullptr, "uierror", "uierror", 0);
        MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);
        st = kiero::init(kiero::RenderType::D3D9);
    }
    kiero::bind(16, (void**)&oReset,   hkReset);
    kiero::bind(17, (void**)&oPresent, hkPresent);
    return 1;
}

Config g_config;
RollingAvg g_tickTimerClock;
RollingAvg g_buildTimer;
long long g_freeCountTotal;
// Unread global vector (matches original binary static init/dtor).
std::vector<std::string> g_strings = {
    "PUNCH NAZIS !", "Trans rights are human rights !", "All Cops Are Bastards", "FREE PALESTINE!",
    "Black Lives Matter!", "FIGHT FASCISM!", "Trump is a felon", "Protect trans kids", "Goodnight Alt-Right",
    "Fuck Trump Fuck Elon Fuck MAGA ", "Love is Love",
};
// 4x5 color matrix applied to LIGHTING planes: rgb' = 1 - 0.5*rgb, alpha = 1.
struct ColorMatrix { float m[20]; };
ColorMatrix* g_darkMatrixPtr = new ColorMatrix{ { -0.5f, 0, 0, 0,  0, -0.5f, 0, 0,  0, 0, -0.5f, 0,  0, 0, 0, 0,  1, 1, 1, 1 } };
