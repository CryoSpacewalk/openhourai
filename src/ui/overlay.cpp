#include "ui/overlay.h"

#include <d3d9.h>
#include <imgui.h>
#include <backends/imgui_impl_dx9.h>
#include <backends/imgui_impl_win32.h>
#include <kiero.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "core/console.h"
#include "core/hotkeys.h"
#include "features/state.h"
#include "ui/cozette_font.inc"
#include "ui/menu.h"

bool g_uiVisible = true;
bool g_mouse45Held = false;

namespace {

using ResetFn   = HRESULT(__stdcall*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
using PresentFn = HRESULT(__stdcall*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);

ResetFn   oReset = nullptr;
PresentFn oPresent = nullptr;
WNDPROC   g_oWndProc = nullptr;

void ApplyStyle() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding    = 0.0f;
    st.FrameRounding     = 0.0f;
    st.ScrollbarRounding = 0.0f;

    st.Colors[ImGuiCol_Text]                 = ImVec4(0.86f, 0.93f, 0.89f, 0.78f);
    st.Colors[ImGuiCol_TextDisabled]         = ImVec4(0.86f, 0.93f, 0.89f, 0.28f);
    st.Colors[ImGuiCol_WindowBg]             = ImVec4(0.13f, 0.14f, 0.17f, 0.85f);
    st.Colors[ImGuiCol_Border]               = ImVec4(0.31f, 0.31f, 1.00f, 0.00f);
    st.Colors[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    st.Colors[ImGuiCol_FrameBg]              = ImVec4(0.20f, 0.22f, 0.27f, 1.00f);
    st.Colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.92f, 0.18f, 0.29f, 0.78f);
    st.Colors[ImGuiCol_FrameBgActive]        = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_TitleBg]              = ImVec4(0.20f, 0.22f, 0.27f, 1.00f);
    st.Colors[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.20f, 0.22f, 0.27f, 0.75f);
    st.Colors[ImGuiCol_TitleBgActive]        = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_MenuBarBg]            = ImVec4(0.20f, 0.22f, 0.27f, 0.47f);
    st.Colors[ImGuiCol_ScrollbarBg]          = ImVec4(0.20f, 0.22f, 0.27f, 1.00f);
    st.Colors[ImGuiCol_ScrollbarGrab]        = ImVec4(0.09f, 0.15f, 0.16f, 1.00f);
    st.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.92f, 0.18f, 0.29f, 0.78f);
    st.Colors[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_CheckMark]            = ImVec4(0.71f, 0.22f, 0.27f, 1.00f);
    st.Colors[ImGuiCol_SliderGrab]           = ImVec4(0.47f, 0.77f, 0.83f, 0.14f);
    st.Colors[ImGuiCol_SliderGrabActive]     = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_Button]               = ImVec4(0.47f, 0.77f, 0.83f, 0.14f);
    st.Colors[ImGuiCol_ButtonHovered]        = ImVec4(0.92f, 0.18f, 0.29f, 0.86f);
    st.Colors[ImGuiCol_ButtonActive]         = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_Header]               = ImVec4(0.92f, 0.18f, 0.29f, 0.76f);
    st.Colors[ImGuiCol_HeaderHovered]        = ImVec4(0.92f, 0.18f, 0.29f, 0.86f);
    st.Colors[ImGuiCol_HeaderActive]         = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_Separator]            = ImVec4(0.14f, 0.16f, 0.19f, 1.00f);
    st.Colors[ImGuiCol_SeparatorHovered]     = ImVec4(0.92f, 0.18f, 0.29f, 0.78f);
    st.Colors[ImGuiCol_SeparatorActive]      = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_ResizeGrip]           = ImVec4(0.47f, 0.77f, 0.83f, 0.04f);
    st.Colors[ImGuiCol_ResizeGripHovered]    = ImVec4(0.92f, 0.18f, 0.29f, 0.78f);
    st.Colors[ImGuiCol_ResizeGripActive]     = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_PlotLines]            = ImVec4(0.86f, 0.93f, 0.89f, 0.63f);
    st.Colors[ImGuiCol_PlotLinesHovered]     = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_PlotHistogram]        = ImVec4(0.86f, 0.93f, 0.89f, 0.63f);
    st.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.92f, 0.18f, 0.29f, 1.00f);
    st.Colors[ImGuiCol_TextSelectedBg]       = ImVec4(0.92f, 0.18f, 0.29f, 0.43f);
    st.Colors[ImGuiCol_PopupBg]              = ImVec4(0.20f, 0.22f, 0.27f, 0.90f);
}

LRESULT CALLBACK SubclassProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    ImGuiIO& io = ImGui::GetIO();
    switch (msg) {
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        std::memset(io.MouseDown, 0, sizeof(io.MouseDown));
        std::memset(io.KeysDown, 0, sizeof(io.KeysDown));
        io.KeyCtrl = io.KeyShift = io.KeyAlt = io.KeySuper = false;
        break;
    }
    return CallWindowProcA(g_oWndProc, h, msg, wp, lp);
}

HRESULT __stdcall hkReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    ImGui_ImplDX9_InvalidateDeviceObjects();
    const HRESULT hr = oReset(dev, pp);
    if (ImGui::GetCurrentContext() && ImGui::GetIO().BackendRendererUserData)
        ImGui_ImplDX9_CreateDeviceObjects();
    return hr;
}

Hotkey* FindBinding(WPARAM msg, const KBDLLHOOKSTRUCT* k) {
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        const ImGuiIO& io = ImGui::GetIO();
        if (k->vkCode) {
            char key[64];
            std::snprintf(key, sizeof(key), "%lu%d%d%d", k->vkCode, io.KeyShift, io.KeyCtrl, io.KeyAlt);
            const auto it = g_hotkeyLookup.find(key);
            if (it != g_hotkeyLookup.end())
                return it->second;
        }
    }
    return nullptr;
}

bool OurProcessHasFocus() {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

int ForwardToImGui(unsigned msg, void* data, bool isMouse) {
    if (!ImGui::GetCurrentContext()) return 0;
    HWND hwnd = static_cast<HWND>(g_clientWindowMain);
    ImGuiIO& io = ImGui::GetIO();

    if (isMouse) {
        auto* ms = static_cast<MSLLHOOKSTRUCT*>(data);
        switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: {
            int b = 0;
            if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK) b = 1;
            else if (msg == WM_MBUTTONDOWN || msg == WM_MBUTTONDBLCLK) b = 2;
            else if (msg == WM_XBUTTONDOWN || msg == WM_XBUTTONDBLCLK) {
                g_mouse45Held = true;
                b = (HIWORD(ms->mouseData) != 1) + 3;
            }
            if (!ImGui::IsAnyMouseDown() && GetCapture() == nullptr) SetCapture(hwnd);
            io.MouseDown[b] = true;
            return (io.WantCaptureMouse && g_uiVisible) ? 1 : 0;
        }
        case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: {
            int b = (msg == WM_RBUTTONUP) ? 1 : 0;
            if (msg == WM_MBUTTONUP) b = 2;
            else if (msg == WM_XBUTTONUP) {
                g_mouse45Held = false;
                b = (HIWORD(ms->mouseData) != 1) + 3;
            }
            io.MouseDown[b] = false;
            if (!ImGui::IsAnyMouseDown() && GetCapture() == hwnd) ReleaseCapture();
            return (io.WantCaptureMouse && g_uiVisible) ? 1 : 0;
        }
        case WM_MOUSEWHEEL:
            io.MouseWheel += static_cast<float>(static_cast<short>(HIWORD(ms->mouseData))) / 120.0f;
            return 0;
        case WM_MOUSEHWHEEL:
            io.MouseWheelH += static_cast<float>(static_cast<short>(HIWORD(ms->mouseData))) / 120.0f;
            return 0;
        default:
            return 0;
        }
    }

    auto* kb = static_cast<KBDLLHOOKSTRUCT*>(data);
    const bool down = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
    switch (msg) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
    case WM_KEYUP:   case WM_SYSKEYUP: {
        if (kb->vkCode == VK_CONTROL || kb->vkCode == VK_SHIFT || kb->vkCode == VK_MENU)
            return 0;

        if (kb->vkCode < 0x200) io.KeysDown[kb->vkCode] = down;
        if (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL) io.KeyCtrl = down;
        if (kb->vkCode == VK_LSHIFT || kb->vkCode == VK_RSHIFT)     io.KeyShift = down;
        if (kb->vkCode == VK_LMENU || kb->vkCode == VK_RMENU)       io.KeyAlt = down;

        if (down) {
            BYTE ks[256]{};
            if (GetKeyboardState(ks)) {
                WCHAR out[12]{};
                if (ToUnicodeEx(kb->vkCode, kb->scanCode, ks, out, 10, 2, GetKeyboardLayout(0))) {
                    for (int i = 0; i < 10; i++) {
                        if (out[i] > 0)
                            io.AddInputCharacterUTF16(out[i]);
                    }
                }
            }
        }
        return (io.WantCaptureKeyboard && g_uiVisible) ? 2 : 1;
    }
    default:
        return 0;
    }
}

LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION || !OurProcessHasFocus())
        return CallNextHookEx(nullptr, code, wp, lp);

    const int r = ForwardToImGui(static_cast<unsigned>(wp), reinterpret_cast<void*>(lp), true);
    if (!r && wp != WM_XBUTTONDOWN && wp != WM_XBUTTONUP)
        return DefWindowProcW(nullptr, 0, wp, lp);
    return 1;
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (!OurProcessHasFocus()) {
        Log("%s [info] KBhook no window focus");
        return CallNextHookEx(nullptr, code, wp, lp);
    }
    if (code != HC_ACTION) {
        Log("%s [info] KBhook no action");
        return CallNextHookEx(nullptr, code, wp, lp);
    }

    const int r = ForwardToImGui(static_cast<unsigned>(wp), reinterpret_cast<void*>(lp), false);
    if (r) {
        auto* k = reinterpret_cast<KBDLLHOOKSTRUCT*>(lp);
        if (g_recordingKey) {
            const DWORD vk = k->vkCode;
            if (vk) {
                const auto it = g_hotkeyLookup.find(g_captureKeyName);
                if (it != g_hotkeyLookup.end())
                    it->second->vk_code = static_cast<int>(vk);
                g_recordingKey = false;
                g_captureKeyName.clear();
                return 1;
            }
        } else {
            if (Hotkey* h = FindBinding(wp, k)) {
                if (RunHotkey(*h)) return 1;
            }
        }
        if (r == 2) return 1;
    }
    return DefWindowProcW(nullptr, 0, wp, lp);
}

DWORD WINAPI InputHookThread(LPVOID) {
    SetWindowsHookExA(WH_MOUSE_LL, MouseHook, GetModuleHandleW(nullptr), 0);
    SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardHook, GetModuleHandleW(nullptr), 0);
    GetMessageW(nullptr, nullptr, 0, 0);
    return 1;
}

HRESULT __stdcall hkPresent(IDirect3DDevice9* dev, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    static bool firstCall = true;
    if (firstCall) {
        firstCall = false;
        D3DDEVICE_CREATION_PARAMETERS cp{};
        dev->GetCreationParameters(&cp);
        g_oWndProc = reinterpret_cast<WNDPROC>(
            SetWindowLongW(cp.hFocusWindow, GWL_WNDPROC, reinterpret_cast<LONG>(SubclassProc)));
        g_clientWindowMain = cp.hFocusWindow;
        CreateThread(nullptr, 0, InputHookThread, nullptr, 0, nullptr);

        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;

        ImGui_ImplWin32_Init(cp.hFocusWindow);
        ImGui_ImplDX9_Init(dev);

        ApplyStyle();

        ImFontConfig cfg;
        cfg.OversampleH = 1;
        cfg.OversampleV = 1;
        cfg.PixelSnapH  = true;
        io.Fonts->AddFontFromMemoryCompressedBase85TTF(cozette_compressed_data_base85, 13.0f, &cfg,
                                                       io.Fonts->GetGlyphRangesCyrillic());
    }

    if (g_uiVisible) {
        dev->BeginScene();
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();

        if (g_gameClientPtr) {
            ImGuiIO& io = ImGui::GetIO();
            io.MousePos.x -= static_cast<float>(g_gameClientPtr->viewportX);
            io.MousePos.y -= static_cast<float>(g_gameClientPtr->viewportY);
        }

        ImGui::NewFrame();
        DrawMainMenu();
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        dev->EndScene();
    }
    return oPresent(dev, a, b, w, r);
}

} // namespace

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
    kiero::bind(16, reinterpret_cast<void**>(&oReset),   reinterpret_cast<void*>(hkReset));
    kiero::bind(17, reinterpret_cast<void**>(&oPresent), reinterpret_cast<void*>(hkPresent));
    return 1;
}
