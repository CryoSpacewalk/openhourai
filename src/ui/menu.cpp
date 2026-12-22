#include "ui/menu.h"

#include <imgui.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_set>

#include "byond/offsets.h"
#include "core/config.h"
#include "core/console.h"
#include "core/hotkeys.h"
#include "core/timers.h"
#include "features/aimbot.h"
#include "features/state.h"

void DrawMainMenu() {
    static bool debug = false;
    static bool showConsole = false;

    ImGui::Begin("Hourai ver. 4.15.1667", nullptr,
                 ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize);

    ImDrawList* bg = ImGui::GetBackgroundDrawList();
    const ImVec2 bgMin = ImGui::GetWindowPos();
    const ImVec2 bgMax{ bgMin.x + ImGui::GetWindowSize().x, bgMin.y + ImGui::GetWindowSize().y };
    bg->PushClipRect(bgMin, bgMax, true);
    bg->AddRectFilled(bgMin, bgMax, IM_COL32(33, 36, 43, 255), 0.0f, ImDrawFlags_None);
    bg->PopClipRect();

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("Options")) {
            ImGui::MenuItem("Debug", "", &debug);
            ImGui::MenuItem("Console", "", &showConsole);
            ImGui::MenuItem("Non-Alive target restriction", "", &g_aliveOnly);
            if (ImGui::MenuItem("Safeguard", "", &g_safeguard))
                g_config.Set("safeguard", g_safeguard ? "1" : "0");
            ImGui::MenuItem("Sort mobs", "", &g_sortMobsByIdFlag);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
    if (showConsole) DrawConsole(&showConsole);

    ImGui::Checkbox("Redirect click to nearest mob (aka aimbot)", &g_autoAim);
    ImGui::TextUnformatted("in 2N+1x2N+1 square around cursor (respects selected target)");
    ImGui::SliderInt("Aimbot radius", &g_redirectRadius, 0, 7);
    ImGui::Checkbox("Highlight aimbot", &g_hlAimbotEnabled);
    ImGui::Checkbox("Autoclicker", &g_autoClickMode);
    ImGui::SliderInt("Autoclicker delay, ms:", &g_clickDelayMs, 50, 1500);
    ImGui::Checkbox("Hold-LMB autoclicker activation", &g_holdPrimaryEnabled);
    ImGui::Checkbox("Require target for aimbot/clicker", &g_needTarget);
    ImGui::Checkbox("Hold Mouse4/5 for aimbot", &g_holdSideMouseReq);
    ImGui::Checkbox("Enable target select", &g_targetSelectEnabled);
    ImGui::Checkbox("Alt+LMB target select", &g_altLmbSelectEnabled);

    if (ImGui::Button(g_fullBright ? "Disable fullbright" : "Enable fullbright"))
        ToggleFullbright();
    if (ImGui::Button("Toggle Vision"))
        SightToggle();
    ImGui::Checkbox("Uncloak mobs", &g_disableCloak);
    ImGui::Checkbox("Mobs/Friends list", &g_showMobListPanel);
    if (ImGui::Button("Help/Controls"))
        g_showHelpOpen = true;

    if (g_showHelpOpen) {
        ImGui::Begin("Notice", &g_showHelpOpen,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize);
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + 400.0f);
        ImGui::TextUnformatted("Made for griefers by griefers.");
        ImGui::TextUnformatted("Tested on local builds: Colonial Marines, Monkeystation, Aurora\n");
        ImGui::TextUnformatted("Please don't use this to compensate for lack of skill.\n");
        ImGui::TextUnformatted("\n");
        ImGui::TextUnformatted("Pause: Toggles between NORMAL/THERMALS/XRAY/ESP\n");
        ImGui::TextUnformatted("Scroll Lock: Toggles autoclicker\n");
        ImGui::TextUnformatted("Insert: Toggles Fullbright\n");
        ImGui::TextUnformatted("Home: Toggles click redirection\n");
        ImGui::TextUnformatted("Shift + Home: Hide/Show GUI\n");
        ImGui::TextUnformatted("MMB (Middle Mouse Button): Select target mob for autoclicker/redirect, or reset target if no mob was clicked\n");
        ImGui::TextUnformatted("\n");
        ImGui::TextUnformatted("There are some additional options in Menu tab, like Console and some Debug info. Safeguard option is used to restrict "
                               "aimbot from targeting unclickable/completely invisible mobs, disabled by default, persistent. You can also change "
                               "font-scale of UI (persistent) if the Debug option is ticked.\n");
        ImGui::TextUnformatted("\n");
        ImGui::TextUnformatted("Spoofer controls are in hourai.ini file in your dreamseeker.exe location. MD5 hash should be 32 hex chars long.\n");
        ImGui::TextUnformatted("If you set the md5 hash to \"0\", it will keep generating new hash every launch. If you set it to \"1\", it will "
                               "write the new hash into config and keep using that for next launches.\n");
        ImGui::TextUnformatted("\n");
        ImGui::TextUnformatted("Unless the CID reverser was enabled at compile time, the \"target-cid\" option will not do anything. The version "
                               "with it will have \"+\" sign in GUI title.\n");
        ImGui::TextUnformatted("If you set the target-cid to 0, it will use the md5 hash, otherwise it will reverse the hash from CID you provided.\n");
        ImGui::TextUnformatted("Warning! Reversing the hash takes a while, so your game will launch with delay. After the reversal, the hash is "
                               "cached in config, and unless you change target-cid, next launches will check the validity of cached version "
                               "and if the cached hash corresponds to entered CID, it will just use it instead.");
        ImGui::PopTextWrapPos();
        if (ImGui::Button("OK")) g_showHelpOpen = false;
        ImGui::End();
    }

    if (ImGui::Button("Edit hotkeys")) g_hotkeyEditorUi = true;

    ImGui::TextUnformatted("Selected target:");
    ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_selected.kind, g_selected.id));
    {
        short ty = 0, tx = 0;
        if (g_playerTileY) std::memcpy(&ty, g_playerTileY, sizeof(ty));
        if (g_selfX)       std::memcpy(&tx, g_selfX, sizeof(tx));
        ImGui::Text("Player X:%i Y:%i", static_cast<int>(tx), static_cast<int>(ty));
    }

    if (debug) {
        if (ImGui::DragFloat("font size:", &g_fontScale, 0.1f, 0.5f, 4.0f))
            g_config.Set("font-size", std::to_string(g_fontScale));
        const double perObj = g_trackedWrappersLive > 0
                                  ? g_buildTimer.Average() / static_cast<double>(g_trackedWrappersLive)
                                  : 0.0;
        ImGui::Text("avg mmi: %.1f \xc2\xb5s (st: %.1f) (%.3f/o)", g_tickTimerClock.Average(), g_buildTimer.Average(), perObj);
        ImGui::Text("btc:%lld fcc:%lld", g_trackedWrappersLive, g_effectsCreated);
    }
    ImGui::End();

    if (g_showMobListPanel) {
        long long playerId = 0;
        ReadPlayerCid(&playerId);
        playerId >>= 32;

        ImGui::Begin("Mobs List", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize);
        ImGui::Checkbox("Highlight friends", &g_hlFriends);
        ImGui::Checkbox("Aimbot", &g_autoAim);
        if (ImGui::Button("Clear friends list", ImVec2(0, 0))) g_friends.clear();

        std::unordered_set<unsigned long long> seen(g_friends.begin(), g_friends.end());

        if (ImGui::TreeNode("Friends")) {
            for (size_t i = 0; i < g_friends.size();) {
                ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(150, 25, 25, 255));
                const bool remove = ImGui::Button(("[-]##rem" + std::to_string(i)).c_str(), ImVec2(0, 0));
                ImGui::PopStyleColor();
                if (remove) {
                    const unsigned long long val = g_friends[i];
                    g_friends.erase(std::remove(g_friends.begin(), g_friends.end(), val), g_friends.end());
                    continue;
                }
                ImGui::SameLine();
                const auto* ref = reinterpret_cast<const ClickRef*>(&g_friends[i]);
                const ImU32 col = (ref->kind == g_selected.kind && ref->id == g_selected.id)
                                      ? IM_COL32(200, 50, 200, 255)
                                      : IM_COL32(50, 200, 50, 255);
                ImGui::PushStyleColor(ImGuiCol_Text, col);
                ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, ref->kind, ref->id));
                ImGui::PopStyleColor();
                ++i;
            }
            ImGui::TreePop();
        }

        for (size_t i = 0; i < g_curMobs.size(); ++i) {
            Wrapper* mob = g_curMobs[i];
            if ((mob->CidI64() >> 32) == playerId) continue;
            if (!seen.insert(mob->CidU64()).second) continue;

            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(25, 150, 25, 255));
            const bool add = ImGui::Button(("[+]##add" + std::to_string(i)).c_str(), ImVec2(0, 0));
            ImGui::PopStyleColor();
            if (add) g_friends.push_back(mob->CidU64());
            ImGui::SameLine();

            const Cid r = mob->ref;
            const char* name = g_cidToName(g_gameObjectRef, g_gameObjectRef, mob->kind, mob->id);
            if (mob->kind == g_selected.kind && r.id == g_selected.id) {
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(200, 50, 200, 255));
                ImGui::Text("%s", name);
                ImGui::PopStyleColor();
            } else {
                const SafeguardStatus st = CheckSafeguard(r);
                if (st == SafeguardStatus::Allowed) {
                    ImGui::Text("%s", name);
                } else {
                    ImU32 col = IM_COL32(100, 50, 100, 255);
                    if (st == SafeguardStatus::Flagged)        col = IM_COL32(60, 90, 160, 255);
                    else if (st == SafeguardStatus::LowHealth) col = IM_COL32(150, 180, 255, 255);
                    ImGui::PushStyleColor(ImGuiCol_Text, col);
                    ImGui::Text("%s", name);
                    ImGui::PopStyleColor();
                }
            }
        }
        ImGui::End();
    }

    if (g_hotkeyEditorUi) {
        ImGui::Begin("Hotkeys", &g_hotkeyEditorUi,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);
        for (const auto& r : g_allHotkeys)
            r->DrawEditor(g_config.path.c_str());
        ImGui::End();
    }
}
