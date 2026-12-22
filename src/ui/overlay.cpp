#include "ui/overlay.h"

#include <d3d9.h>
#include <imgui.h>
#include <backends/imgui_impl_dx9.h>
#include <backends/imgui_impl_win32.h>
#include <kiero.h>

#include <cstdio>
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

bool g_modShift = false;
bool g_modCtrl  = false;
bool g_modAlt   = false;
int  g_mouseDownMask = 0;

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

ImGuiKey VkToImGuiKey(DWORD vk, DWORD scancode) {
    switch (vk) {
    case VK_TAB:        return ImGuiKey_Tab;
    case VK_LEFT:       return ImGuiKey_LeftArrow;
    case VK_RIGHT:      return ImGuiKey_RightArrow;
    case VK_UP:         return ImGuiKey_UpArrow;
    case VK_DOWN:       return ImGuiKey_DownArrow;
    case VK_PRIOR:      return ImGuiKey_PageUp;
    case VK_NEXT:       return ImGuiKey_PageDown;
    case VK_HOME:       return ImGuiKey_Home;
    case VK_END:        return ImGuiKey_End;
    case VK_INSERT:     return ImGuiKey_Insert;
    case VK_DELETE:     return ImGuiKey_Delete;
    case VK_BACK:       return ImGuiKey_Backspace;
    case VK_SPACE:      return ImGuiKey_Space;
    case VK_RETURN:     return ImGuiKey_Enter;
    case VK_ESCAPE:     return ImGuiKey_Escape;
    case VK_CAPITAL:    return ImGuiKey_CapsLock;
    case VK_SCROLL:     return ImGuiKey_ScrollLock;
    case VK_NUMLOCK:    return ImGuiKey_NumLock;
    case VK_SNAPSHOT:   return ImGuiKey_PrintScreen;
    case VK_PAUSE:      return ImGuiKey_Pause;
    case VK_NUMPAD0:    return ImGuiKey_Keypad0;
    case VK_NUMPAD1:    return ImGuiKey_Keypad1;
    case VK_NUMPAD2:    return ImGuiKey_Keypad2;
    case VK_NUMPAD3:    return ImGuiKey_Keypad3;
    case VK_NUMPAD4:    return ImGuiKey_Keypad4;
    case VK_NUMPAD5:    return ImGuiKey_Keypad5;
    case VK_NUMPAD6:    return ImGuiKey_Keypad6;
    case VK_NUMPAD7:    return ImGuiKey_Keypad7;
    case VK_NUMPAD8:    return ImGuiKey_Keypad8;
    case VK_NUMPAD9:    return ImGuiKey_Keypad9;
    case VK_DECIMAL:    return ImGuiKey_KeypadDecimal;
    case VK_DIVIDE:     return ImGuiKey_KeypadDivide;
    case VK_MULTIPLY:   return ImGuiKey_KeypadMultiply;
    case VK_SUBTRACT:   return ImGuiKey_KeypadSubtract;
    case VK_ADD:        return ImGuiKey_KeypadAdd;
    case VK_LSHIFT:     return ImGuiKey_LeftShift;
    case VK_LCONTROL:   return ImGuiKey_LeftCtrl;
    case VK_LMENU:      return ImGuiKey_LeftAlt;
    case VK_LWIN:       return ImGuiKey_LeftSuper;
    case VK_RSHIFT:     return ImGuiKey_RightShift;
    case VK_RCONTROL:   return ImGuiKey_RightCtrl;
    case VK_RMENU:      return ImGuiKey_RightAlt;
    case VK_RWIN:       return ImGuiKey_RightSuper;
    case VK_APPS:       return ImGuiKey_Menu;
    case '0':           return ImGuiKey_0;
    case '1':           return ImGuiKey_1;
    case '2':           return ImGuiKey_2;
    case '3':           return ImGuiKey_3;
    case '4':           return ImGuiKey_4;
    case '5':           return ImGuiKey_5;
    case '6':           return ImGuiKey_6;
    case '7':           return ImGuiKey_7;
    case '8':           return ImGuiKey_8;
    case '9':           return ImGuiKey_9;
    case 'A':           return ImGuiKey_A;
    case 'B':           return ImGuiKey_B;
    case 'C':           return ImGuiKey_C;
    case 'D':           return ImGuiKey_D;
    case 'E':           return ImGuiKey_E;
    case 'F':           return ImGuiKey_F;
    case 'G':           return ImGuiKey_G;
    case 'H':           return ImGuiKey_H;
    case 'I':           return ImGuiKey_I;
    case 'J':           return ImGuiKey_J;
    case 'K':           return ImGuiKey_K;
    case 'L':           return ImGuiKey_L;
    case 'M':           return ImGuiKey_M;
    case 'N':           return ImGuiKey_N;
    case 'O':           return ImGuiKey_O;
    case 'P':           return ImGuiKey_P;
    case 'Q':           return ImGuiKey_Q;
    case 'R':           return ImGuiKey_R;
    case 'S':           return ImGuiKey_S;
    case 'T':           return ImGuiKey_T;
    case 'U':           return ImGuiKey_U;
    case 'V':           return ImGuiKey_V;
    case 'W':           return ImGuiKey_W;
    case 'X':           return ImGuiKey_X;
    case 'Y':           return ImGuiKey_Y;
    case 'Z':           return ImGuiKey_Z;
    case VK_F1:         return ImGuiKey_F1;
    case VK_F2:         return ImGuiKey_F2;
    case VK_F3:         return ImGuiKey_F3;
    case VK_F4:         return ImGuiKey_F4;
    case VK_F5:         return ImGuiKey_F5;
    case VK_F6:         return ImGuiKey_F6;
    case VK_F7:         return ImGuiKey_F7;
    case VK_F8:         return ImGuiKey_F8;
    case VK_F9:         return ImGuiKey_F9;
    case VK_F10:        return ImGuiKey_F10;
    case VK_F11:        return ImGuiKey_F11;
    case VK_F12:        return ImGuiKey_F12;
    default:            break;
    }

    switch (scancode) {
    case 41: return ImGuiKey_GraveAccent;
    case 12: return ImGuiKey_Minus;
    case 13: return ImGuiKey_Equal;
    case 26: return ImGuiKey_LeftBracket;
    case 27: return ImGuiKey_RightBracket;
    case 86: return ImGuiKey_Oem102;
    case 43: return ImGuiKey_Backslash;
    case 39: return ImGuiKey_Semicolon;
    case 40: return ImGuiKey_Apostrophe;
    case 51: return ImGuiKey_Comma;
    case 52: return ImGuiKey_Period;
    case 53: return ImGuiKey_Slash;
    default: return ImGuiKey_None;
    }
}

LRESULT CALLBACK SubclassProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        g_modShift = g_modCtrl = g_modAlt = false;
        g_mouseDownMask = 0;
        if (ImGui::GetCurrentContext())
            ImGui::GetIO().AddFocusEvent(msg == WM_SETFOCUS);
        break;
    }
    return CallWindowProcW(g_oWndProc, h, msg, wp, lp);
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
        if (k->vkCode) {
            char key[64];
            std::snprintf(key, sizeof(key), "%lu%d%d%d", k->vkCode, g_modShift ? 1 : 0, g_modCtrl ? 1 : 0, g_modAlt ? 1 : 0);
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
            g_mouseDownMask |= (1 << b);
            io.AddMouseButtonEvent(b, true);
            return (io.WantCaptureMouse && g_uiVisible) ? 1 : 0;
        }
        case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: {
            int b = (msg == WM_RBUTTONUP) ? 1 : 0;
            if (msg == WM_MBUTTONUP) b = 2;
            else if (msg == WM_XBUTTONUP) {
                g_mouse45Held = false;
                b = (HIWORD(ms->mouseData) != 1) + 3;
            }
            g_mouseDownMask &= ~(1 << b);
            io.AddMouseButtonEvent(b, false);
            return (io.WantCaptureMouse && g_uiVisible) ? 1 : 0;
        }
        case WM_MOUSEWHEEL:
            io.AddMouseWheelEvent(0.0f, static_cast<float>(static_cast<short>(HIWORD(ms->mouseData))) / 120.0f);
            return 0;
        case WM_MOUSEHWHEEL:
            io.AddMouseWheelEvent(static_cast<float>(static_cast<short>(HIWORD(ms->mouseData))) / 120.0f, 0.0f);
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

        if (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL) {
            g_modCtrl = down;
            io.AddKeyEvent(ImGuiMod_Ctrl, down);
        }
        if (kb->vkCode == VK_LSHIFT || kb->vkCode == VK_RSHIFT) {
            g_modShift = down;
            io.AddKeyEvent(ImGuiMod_Shift, down);
        }
        if (kb->vkCode == VK_LMENU || kb->vkCode == VK_RMENU) {
            g_modAlt = down;
            io.AddKeyEvent(ImGuiMod_Alt, down);
        }
        if (kb->vkCode == VK_LWIN || kb->vkCode == VK_RWIN)
            io.AddKeyEvent(ImGuiMod_Super, down);

        const ImGuiKey key = VkToImGuiKey(kb->vkCode, kb->scanCode);
        if (key != ImGuiKey_None) {
            io.AddKeyEvent(key, down);
            io.SetKeyEventNativeData(key, static_cast<int>(kb->vkCode), static_cast<int>(kb->scanCode));
        }

        if (down) {
            BYTE ks[256]{};
            if (GetKeyboardState(ks)) {
                WCHAR out[12]{};
                const int n = ToUnicodeEx(kb->vkCode, kb->scanCode, ks, out, 10, 2, GetKeyboardLayout(0));
                if (n > 0) {
                    for (int i = 0; i < n && i < 10; i++) {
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
        return CallNextHookEx(nullptr, code, wp, lp);
    return 1;
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION || !OurProcessHasFocus())
        return CallNextHookEx(nullptr, code, wp, lp);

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
    return CallNextHookEx(nullptr, code, wp, lp);
}

DWORD WINAPI InputHookThread(LPVOID) {
    HHOOK mouseHook = SetWindowsHookExW(WH_MOUSE_LL, MouseHook, GetModuleHandleW(nullptr), 0);
    HHOOK kbHook    = SetWindowsHookExW(WH_KEYBOARD_LL, KeyboardHook, GetModuleHandleW(nullptr), 0);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (mouseHook) UnhookWindowsHookEx(mouseHook);
    if (kbHook)    UnhookWindowsHookEx(kbHook);
    return 0;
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
        if (HANDLE th = CreateThread(nullptr, 0, InputHookThread, nullptr, 0, nullptr))
            CloseHandle(th);

        IMGUI_CHECKVERSION();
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
        io.Fonts->AddFontFromMemoryCompressedBase85TTF(cozette_compressed_data_base85, 13.0f, &cfg);
    }

    if (g_uiVisible) {
        ImGui::GetStyle().FontScaleMain = g_fontScale;
        dev->BeginScene();
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();

        if (g_gameClientPtr && g_clientWindowMain) {
            POINT pos{};
            if (GetCursorPos(&pos) && ScreenToClient(static_cast<HWND>(g_clientWindowMain), &pos)) {
                ImGui::GetIO().AddMousePosEvent(
                    static_cast<float>(pos.x - g_gameClientPtr->viewportX),
                    static_cast<float>(pos.y - g_gameClientPtr->viewportY));
            }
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

DWORD WINAPI UiThread(LPVOID) {
    Log("%s Created UI thread");
    if (g_uiAutoStart) Sleep(8000);
    else               MessageBoxA(nullptr, "click OK once fully loaded and in fullscreen", "load", 0);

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
