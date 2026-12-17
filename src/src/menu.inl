enum class SafeguardStatus { Allowed, Flagged, LowHealth, Blocked };

static SafeguardStatus CheckSafeguard(ObjRef r) {
    if (!g_safeguard) return SafeguardStatus::Allowed;
    int* type = LookupObject(r);
    if (!type) return SafeguardStatus::Allowed;
    if (AsTypeRec(type)->safeguardFlags & 0x30) return SafeguardStatus::Flagged;
    if (AsTypeRec(type)->minHealthLevel < 10) return SafeguardStatus::LowHealth;
    return SafeguardAllows(r) ? SafeguardStatus::Allowed : SafeguardStatus::Blocked;
}

static inline void SaveSafeguardVal(const std::string& key, const char* val) {
    std::string sgVal(val);
    g_config.Set(key, sgVal);
}

void DrawMainMenu() {
    static bool debug = false;
    static bool showConsole = false;
    ImGui::Begin("Hourai ver. 4.15.1667", nullptr,
        ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize);
    ImDrawList* bg = ImGui::GetBackgroundDrawList();
    ImGui::GetFont()->Scale = g_fontScale;
    ImVec2 bgMin = ImGui::GetWindowPos();
    ImVec2 bgMax{ bgMin.x + ImGui::GetWindowSize().x, bgMin.y + ImGui::GetWindowSize().y };
    bg->PushClipRect(bgMin, bgMax, true);
    bg->AddRectFilled(bgMin, bgMax, IM_COL32(33, 36, 43, 255), 0.0f, 0);

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("Options")) {
            ImGui::MenuItem("Debug", "", &debug);
            ImGui::MenuItem("Console", "", &showConsole);
            ImGui::MenuItem("Non-Alive target restriction", "", &g_aliveOnly);
            if (ImGui::MenuItem("Safeguard", "", &g_safeguard)) {
                std::string sgKey("safeguard");
                SaveSafeguardVal(sgKey, g_safeguard ? "1" : "0");
            }
            ImGui::MenuItem("Sort mobs", "", &gMobSortActive);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
    if (showConsole) DrawConsole(&showConsole);

    ImGui::Checkbox("Redirect click to nearest mob (aka aimbot)", &g_autoAim);
    ImGui::Text("in 2N+1x2N+1 square around cursor (respects selected target)");
    ImGui::SliderInt("Aimbot radius", &g_redirectRadius, 0, 7);
    ImGui::Checkbox("Highlight aimbot", &g_hlAimbotEnabled);
    ImGui::Checkbox("Autoclicker", &g_autoClickMode);
    ImGui::SliderInt("Autoclicker delay, ms:", &g_clickDelayMs, 50, 1500);
    ImGui::Checkbox("Hold-LMB autoclicker activation", &g_holdPrimaryEnabled);
    ImGui::Checkbox("Require target for aimbot/clicker", &g_needTarget);
    ImGui::Checkbox("Hold Mouse4/5 for aimbot", &g_holdSideMouseReq);
    ImGui::Checkbox("Enable target select", &g_targetSelectEnabled);
    ImGui::Checkbox("Alt+LMB target select", &g_altLmbSelectEnabled);

    if (ImGui::Button(g_fullBright ? "Disable fullbright" : "Enable fullbright")) {   // same logic as the hotkey
        BYTE* o = *g_gameObjectRef;
        if (!g_fullBright) { g_storedLightByte = AsGameObj(o)->lightLevel; AsGameObj(o)->lightLevel = 100; }
        else if (AsGameObj(o)->lightLevel == 'd') AsGameObj(o)->lightLevel = g_storedLightByte;
        g_fullBright = !g_fullBright;
    }
    if (ImGui::Button("Toggle Vision")) SightToggle();
    ImGui::Checkbox("Uncloak mobs", &g_disableCloak);
    ImGui::Checkbox("Mobs/Friends list", &g_showMobListPanel);
    if (ImGui::Button("Help/Controls")) g_showHelpOpen = true;
    if (g_showHelpOpen) {
        ImGui::Begin("Notice", &g_showHelpOpen,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize);
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + 400.0f);
        ImGui::Text("Made for griefers by griefers.");
        ImGui::Text("Tested on local builds: Colonial Marines, Monkeystation, Aurora\n");
        ImGui::Text("Please don't use this to compensate for lack of skill.\n");
        ImGui::Text("\n");
        ImGui::Text("Pause: Toggles between NORMAL/THERMALS/XRAY/ESP\n");
        ImGui::Text("Scroll Lock: Toggles autoclicker\n");
        ImGui::Text("Insert: Toggles Fullbright\n");
        ImGui::Text("Home: Toggles click redirection\n");
        ImGui::Text("Shift + Home: Hide/Show GUI\n");
        ImGui::Text("MMB (Middle Mouse Button): Select target mob for autoclicker/redirect, or reset target if no mob was clicked\n");
        ImGui::Text("\n");
        ImGui::Text("There are some additional options in Menu tab, like Console and some Debug info. Safeguard optionis used to restrict "
                    "aimbot from targeting unclickable/completely invisible mobs, disabled bydefault, persistent. You can also change "
                    "font-scale of UI(persistent) if the Debug option is ticked.\n");
        ImGui::Text("\n");
        // These five lines are help text only. In this binary the claimed optional CID
        // reverser is absent; target-cid/cached-hash are not acted on by LoadConfig.
        ImGui::Text("Spoofer controls are in hourai.ini file in your dreamseeker.exe location. MD5 hash should be 32 hex chars long.\n");
        ImGui::Text("If you set the md5 hash to \"0\", it will keep generating new hash every launch. If you set it to \"1\", it will "
                    "write the new hash into config and keep using that for next launches.\n");
        ImGui::Text("\n");
        ImGui::Text("Unless the CID reverser was enabled at compile time, the \"target-cid\" option will not do anything. The version "
                    "with it will have \"+\" sign in GUI title. \n");
        ImGui::Text("If you set the replacement-cid to 0, it will use the md5 hash, otherwise it will reverse the hash from CID you provided.\n");
        ImGui::Text("Warning! Reversing the hash takes a while, so your game will launch with delay. After the reversal, the hash is "
                    "cached in config, and unless you change replacement CID, next launches will check the validity of cached version "
                    "and if the cached hash corresponds to entered CID, it will just use it instead.");
        if (ImGui::Button("OK")) g_showHelpOpen = false;
        ImGui::End();
    }
    if (ImGui::Button("Edit hotkeys")) g_hotkeyEditorUi = true;

    ImGui::Text("Selected target:");
    ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, (int)g_lastSelKind, (int)g_lastSelId));
    { short ty, tx; memcpy(&ty, g_playerTileY, sizeof ty); int py = ty; memcpy(&tx, g_selfX, sizeof tx); int px = tx; ImGui::Text("Player X:%i Y:%i", px, py); }

    if (debug) {
        if (ImGui::DragFloat("font size:", &g_fontScale, 0.1f, 0.5f, 4.0f)) {
            std::string key("font-size");
            {
                std::string val = std::to_string(g_fontScale);
                g_config.vals[key] = val;
                WritePrivateProfileStringA(g_config.section.c_str(), key.c_str(), val.c_str(), g_config.path.c_str());
            }
        }
        ImGui::Text("avg mmi: %.1f \xc2\xb5s (st: %.1f) (%.3f/o)", g_tickTimerClock.Average(), g_buildTimer.Average(),
                    g_buildTimer.Average() / (double)(long long)g_trackedWrappersLive);
        ImGui::Text("btc:%lld fcc:%lld", (long long)g_trackedWrappersLive, g_freeCountTotal);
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

        std::unordered_set<unsigned long long> seen;
        for (size_t i = 0; i < g_friends.size(); ++i) seen.insert(g_friends[i]);

        if (ImGui::TreeNode("Friends")) {
            for (size_t i = 0; i < g_friends.size(); ++i) {
                ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(150, 25, 25, 255));
                bool remove = ImGui::Button(("[-]##rem" + std::to_string(i)).c_str(), ImVec2(0, 0));
                if (remove) {
                    g_friends.erase(std::remove(g_friends.begin(), g_friends.end(), g_friends[i]), g_friends.end()); }
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImU32 col = (reinterpret_cast<const ClickRef*>(&g_friends[i])->kind == (int)g_lastSelKind && reinterpret_cast<const ClickRef*>(&g_friends[i])->id == (int)g_lastSelId)
                    ? IM_COL32(200, 50, 200, 255) : IM_COL32(50, 200, 50, 255);
                ImGui::PushStyleColor(ImGuiCol_Text, col);
                ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, reinterpret_cast<const ClickRef*>(&g_friends[i])->kind, reinterpret_cast<const ClickRef*>(&g_friends[i])->id));
                ImGui::PopStyleColor();
            }
            ImGui::TreePop();
        }

        for (size_t i = 0; i < g_curMobs.size(); ++i) {
            if ((*reinterpret_cast<const long long*>(g_curMobs[i]) >> 32) == playerId) continue;
            int id0 = g_curMobs[i]->id, kind0 = g_curMobs[i]->kind;
            if (seen.count(std::bit_cast<unsigned long long>(ClickRef{ kind0, id0 }))) continue;
            seen.insert(std::bit_cast<unsigned long long>(ClickRef{ kind0, id0 }));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(25, 150, 25, 255));
            bool add = ImGui::Button(("[+]##add" + std::to_string(i)).c_str(), ImVec2(0, 0));
            if (add) g_friends.push_back(std::bit_cast<unsigned long long>(ClickRef{ g_curMobs[i]->kind, g_curMobs[i]->id }));
            // Note: green button style color is not popped (matches original binary).
            ImGui::SameLine();
            ObjRef r = g_curMobs[i]->ref; int kind = g_curMobs[i]->kind, id = r.id;
            if (kind == (int)g_lastSelKind && id == (int)g_lastSelId) { ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(200, 50, 200, 255)); ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
            else {
                SafeguardStatus st = CheckSafeguard(r);
                if (st == SafeguardStatus::Allowed) goto plain;
                if (st == SafeguardStatus::Flagged) { ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(60, 90, 160, 255)); ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); continue; }
                else if (st == SafeguardStatus::LowHealth) { ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 180, 255, 255)); ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
                else { ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 50, 100, 255)); ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
            }
            continue;
        plain:
            ImGui::Text("%s", g_cidToName(g_gameObjectRef, g_gameObjectRef, g_curMobs[i]->kind, g_curMobs[i]->id));
        }
        ImGui::End();
    }
    if (g_hotkeyEditorUi) {
        ImGui::Begin("Hotkeys", &g_hotkeyEditorUi,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);
        for (Hotkey* const& r : g_bHotkeyList) r->DrawEditor(g_config.path.c_str());
        ImGui::End();
    }
}

