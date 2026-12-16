void DrawMainMenu() {                                    // FUN_1000cb60
    static bool debug = false;                           // DAT_1005c268 (function-local static COMDAT)
    static bool showConsole = false;                     // DAT_1005c25c (function-local static COMDAT)
    ImGui::Begin("Hourai ver. 4.15.1667", nullptr, 0x44a);   // flags: MenuBar | AlwaysAutoResize | ... (0x44a)
    // Inlined in the original: the window's background is painted on the background draw list (clipped to the window rect),
    // and the global font scale is applied to the current font (g.Font->Scale, not the window's FontWindowScale).
    ImDrawList* bg = ImGui::GetBackgroundDrawList();         // FUN_10017cf0(viewport[0], 0, "##Background")
    ImGui::GetFont()->Scale = g_fontScale;                   // *(float*)(g.Font + 0x44)
    // Round 79: GetWindowPos() / GetWindowSize() by value (the original copies both through stack ImVec2s).
    ImVec2 bgMin = ImGui::GetWindowPos();
    // Round 208 (prodsearch dm_new): brace (list) initialisation - with `bgMax(...)` LTCG loads pos.x / pos.y into
    // xmm1 / xmm0; the original's xmm0 / xmm1 order comes with `bgMax{...}` (plain C++, no emulation).
    ImVec2 bgMax{ bgMin.x + ImGui::GetWindowSize().x, bgMin.y + ImGui::GetWindowSize().y };
    bg->PushClipRect(bgMin, bgMax, true);                    // intersect, not popped again
    bg->AddRectFilled(bgMin, bgMax, 0xff2b2421, 0.0f, 0);    // FUN_10030d00

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("Options")) {                       // title literal not captured; items below
            ImGui::MenuItem("Debug", "", &debug);   // round 93: pointer overload (inlined: movzx push, then cmp/sete toggle)
            ImGui::MenuItem("Console", "", &showConsole);
            ImGui::MenuItem("Non-Alive target restriction", "", &g_aliveOnly);
            if (ImGui::MenuItem("Safeguard", "", &g_safeguard)) {
                // Round 168: plain strings. The value's ~basic_string is inlined as in the original through inline_decisions.txt
                // (EMULATION; was IStr, rounds 99-100); the key's stays out of line (0x1000ceff), as LTCG decides by itself. The
                // value lives in an inner block: its inlined destructor then ends the object's lifetime at once and the three
                // reset stores die (the original has none).
                std::string sgKey("safeguard");                  // key built first, then the "1"/"0" value (FUN_10006490)
                { std::string sgVal(g_safeguard ? "1" : "0");
                g_bCfg.Set(sgKey, sgVal); }                         // FUN_10004fb0
            }
            ImGui::MenuItem("Sort mobs", "", &g_sortMobs_);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
    if (showConsole) DrawConsole(&showConsole);

    ImGui::Checkbox("Redirect click to nearest mob (aka aimbot)", &g_aimbot5);
    ImGui::Text("in 2N+1x2N+1 square around cursor (respects selected target)");
    ImGui::SliderInt("Aimbot radius", &g_redirectRadius, 0, 7);
    ImGui::Checkbox("Highlight aimbot", &g_hlAimbotEnabled);
    ImGui::Checkbox("Autoclicker", &g_curAutoclick);
    ImGui::SliderInt("Autoclicker delay, ms:", &g_clickDelayMs, 50, 1500);
    ImGui::Checkbox("Hold-LMB autoclicker activation", &g_holdLmbVal);
    ImGui::Checkbox("Require target for aimbot/clicker", &g_needTarget);
    ImGui::Checkbox("Hold Mouse4/5 for aimbot", &g_holdMouse45Flag);
    ImGui::Checkbox("Enable target select", &g_bTargetSelect);
    ImGui::Checkbox("Alt+LMB target select", &g_bAltLmbSelect);

    if (ImGui::Button(fullbright ? "Disable fullbright" : "Enable fullbright")) {   // same logic as the hotkey
        BYTE* o = *g_gameObjOn;
        if (!fullbright) { g_savedLightByteVar = AsGameObj(o)->lightLevel; AsGameObj(o)->lightLevel = 100; }
        else if (AsGameObj(o)->lightLevel == 'd') AsGameObj(o)->lightLevel = g_savedLightByteVar;
        fullbright = !fullbright;
    }
    if (ImGui::Button("Toggle Vision")) SightToggle();
    ImGui::Checkbox("Uncloak mobs", &g_bUncloak);
    ImGui::Checkbox("Mobs/Friends list", &g_bMobsList);
    if (ImGui::Button("Help/Controls")) g_showHelpVal = true;
    // Round 87: the help window is written here, inside DrawMainMenu (it was a separate HelpWindow() that LTCG inlined):
    // the original's literal pool has its text right after "Help/Controls" and before "Edit hotkeys" (literals are
    // placed in lexical first-occurrence order).
    if (g_showHelpVal) {
        ImGui::Begin("Notice", &g_showHelpVal, 0x6a);
        // 0x1000d12e..d156: GetCursorPos().x + 400.0f (DC.CursorPos.x - Pos.x + Scroll.x; constant 0x10056c9c), no Separator,
        // never popped (the per-window wrap stack is reset by the next Begin). Round 65.
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + 400.0f);
        ImGui::Text("Made for griefers by griefers.");
        ImGui::Text("Tested on local builds: Colonial Marines, Monkeystation, Aurora\n");
        ImGui::Text("Please don't use this to compensate for lack of skill.\n");
        ImGui::Text("\n");                                  // blank line: Text(&"\n" at 0x1004ba14), 4x in the original
        ImGui::Text("Pause: Toggles between NORMAL/THERMALS/XRAY/ESP\n");
        ImGui::Text("Scroll Lock: Toggles autoclicker\n");
        ImGui::Text("Insert: Toggles Fullbright\n");
        ImGui::Text("Home: Toggles click redirection\n");
        ImGui::Text("Shift + Home: Hide/Show GUI\n");
        ImGui::Text("MMB (Middle Mouse Button): Select target mob for autoclicker/redirect, or reset target if no mob was clicked\n");
        ImGui::Text("\n");                                  // blank line: Text(&"\n" at 0x1004ba14), 4x in the original
        ImGui::Text("There are some additional options in Menu tab, like Console and some Debug info. Safeguard optionis used to restrict "
                    "aimbot from targeting unclickable/completely invisible mobs, disabled bydefault, persistent. You can also change "
                    "font-scale of UI(persistent) if the Debug option is ticked.\n");
        ImGui::Text("\n");                                  // blank line: Text(&"\n" at 0x1004ba14), 4x in the original
        // These five lines are help text only. In this binary the claimed optional CID
        // reverser is absent; target-cid/cached-hash are not acted on by LoadConfig.
        ImGui::Text("Spoofer controls are in hourai.ini file in your dreamseeker.exe location. MD5 hash should be 32 hex chars long.\n");
        ImGui::Text("If you set the md5 hash to \"0\", it will keep generating new hash every launch. If you set it to \"1\", it will "
                    "write the new hash into config and keep using that for next launches.\n");
        ImGui::Text("\n");                                  // blank line: Text(&"\n" at 0x1004ba14), 4x in the original
        ImGui::Text("Unless the CID reverser was enabled at compile time, the \"target-cid\" option will not do anything. The version "
                    "with it will have \"+\" sign in GUI title. \n");
        ImGui::Text("If you set the replacement-cid to 0, it will use the md5 hash, otherwise it will reverse the hash from CID you provided.\n");
        ImGui::Text("Warning! Reversing the hash takes a while, so your game will launch with delay. After the reversal, the hash is "
                    "cached in config, and unless you change replacement CID, next launches will check the validity of cached version "
                    "and if the cached hash corresponds to entered CID, it will just use it instead.");
        if (ImGui::Button("OK")) g_showHelpVal = false;        // label literal at 0x1004a700 (verified: "OK")
        ImGui::End();
    }
    if (ImGui::Button("Edit hotkeys")) g_editHotkeys_9 = true;

    ImGui::Text("Selected target:");
    ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, (int)g_lastSelKind, (int)g_lastSelId));   // 0x1000d2c2 (literal 0x1004a718 = "%s")
    // Round 155: 16-bit copies converted afterwards give the original's movzx word + movsx ecx,ax / cwde (a plain
    // *g_theP24 gives one movsx; casts, volatile, bit_cast, getters (also cross-TU) all fold the same).
    { short ty, tx; memcpy(&ty, g_p049, sizeof ty); int py = ty; memcpy(&tx, g_theP24, sizeof tx); int px = tx; ImGui::Text("Player X:%i Y:%i", px, py); }                                // 0x1000d2df: the scanned position

    if (debug) {
        // Drag 0.5..4.0 (speed 0.1f) on the font scale; a change is saved as [settings] font-size=<"%f"> (literal 0x1004a6d8 = "%f",
        // key 0x1004b10c = "font-size"): value map entry first, then WritePrivateProfileStringA.
        // Round 73: a DragFloat, not a SliderFloat: 1003a110 calls 10041f30 = DragBehaviorT<float> (DragSpeedDefaultRatio
        // +0x2ed0, DragCurrentAccum +0x2ecc); the 0.1f in xmm3 is v_speed (0x10056ba0), format "%.3f" is the default.
        if (ImGui::DragFloat("font size:", &g_fontScale, 0.1f, 0.5f, 4.0f)) {   // label read from the LTCG clone 1003a110
            // Key string built first (local_70), then std::to_string(float) = _scprintf 10001e10 + sprintf_s 10001dd0
            // with "%f" (local_88); vals[key] = val (FUN_10010b90 + assign 1000fb90); val destroyed before key.
            // Round 102: plain strings again (the rounds 99-101 IStr form here kept the Safeguard value's ~basic_string out
            // of line once the button colours took the ImU32 form; plain, LTCG inlines 7 string destructors and calls 1,
            // as the original).
            // Round 124: the value is move-assigned into the map and `val` is a reference to the map's string, so no local
            // string is destroyed here (the plain local kept _Tidy_deallocate's three reset stores, +18 B); DrawMainMenu then
            // ends before 0x1000e2c0 as in the original (size closure; judge ratio 0.804 -> 0.790).
            std::string key("font-size");
            {
                std::string val = std::to_string(g_fontScale);
                g_bCfg.vals[key] = val;
                WritePrivateProfileStringA(g_bCfg.section.c_str(), key.c_str(), val.c_str(), g_bCfg.path.c_str());
            }
        }
        // 1000d549..1000d639 (disassembly): args evaluated right to left, st average computed twice (inlined Average()),
        // btc (int64 0x1005bec0) converted with __ltod3. "\xc2\xb5" = UTF-8 micro sign, as in the original .rdata.
        ImGui::Text("avg mmi: %.1f \xc2\xb5s (st: %.1f) (%.3f/o)", g_curMmiTimer.Average(), s_stTimer.Average(),
                    s_stTimer.Average() / (double)(long long)g_wrapperCount_2);   // literal at 0x1004c030
        ImGui::Text("btc:%lld fcc:%lld", (long long)g_wrapperCount_2, fcc);    // 0x1005bec0, 0x1005be58
    }
    ImGui::End();

    if (g_bMobsList) {
        // FUN_1000cb60 tail (0x1000d6xx..0x1000e2xx), read 2026-11-29. Colours decoded from the float constants.
        // Round 75: same shape as RedirectClick: zeroed 8-byte slot, __stdcall (callee pops), high dword sign-extended.
        long long playerId = 0;
        reinterpret_cast<void (__stdcall*)(long long*)>(g_getPlayerXY1)(&playerId);   // (*DAT_1005bf18)(&pid) = DSStat::GetDefaultStatCid
        playerId >>= 32;
        ImGui::Begin("Mobs List", nullptr, 0x42);
        ImGui::Checkbox("Highlight friends", &g_hlFriends);
        ImGui::Checkbox("Aimbot", &g_aimbot5);
        if (ImGui::Button("Clear friends list", ImVec2(0, 0))) g_friends.clear();

        // Same set type as BuildFrameObjects' (std::unordered_set<unsigned long long>, key kind | id << 32 = the bytes of a Pt):
        // the original shares ctor 1000e630, dtor 1000adc0, hash 100122f0 and _Find_last 10012360 between the two functions.
        // Default-constructed, then filled by an index loop over g_friends (rebuilt every frame).
        std::unordered_set<unsigned long long> seen;
        for (size_t i = 0; i < g_friends.size(); ++i) seen.insert(g_friends[i]);

        // TreeNode("Friends") is inlined down to TreeNodeBehavior in the original: GetCurrentWindow (WriteAccessed = 1), the
        // SkipItems test, window->GetID("Friends") (hash + KeepAliveID), then FUN_1003fe50 = TreeNodeBehavior(id, 0, label, NULL).
        ImGuiWindow* fw = ImGui::GetCurrentWindow();
        bool friendsOpen = false;
        if (!fw->SkipItems) friendsOpen = ImGui::TreeNodeBehavior(fw->GetID("Friends"), 0, "Friends", nullptr);
        if (friendsOpen) {
            for (size_t i = 0; i < g_friends.size(); ++i) {
                // round 99: no local copy / reference - g_friends[i] is read where used (kind = low dword, id = high dword): the
                // original's first read of the row is after Button/erase (0x1000dc12) and it re-reads data() after PushStyleColor
                ImGui::PushStyleColor(7, IM_COL32(150, 25, 25, 255));   // red "remove" button (colour index 7 as in the binary)
                // round 102: the ImU32 overload - its inlined ColorConvertU32ToFloat4 folds to four immediate stores into
                // Style.Colors[7], as in the original (ImVec4/ImColor gave one movaps of a 16-byte constant)
                bool remove = ImGui::Button(("[-]##rem" + std::to_string(i)).c_str(), ImVec2(0, 0));
                if (remove)
                    // std::remove by value (the element itself, by reference): vectorized find FUN_10047200, then the
                    // compaction loop re-reading g_friends[i] each step, then erase (memmove 10048606), as in the original.
                    g_friends.erase(std::remove(g_friends.begin(), g_friends.end(), g_friends[i]), g_friends.end());
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImU32 col = (((const Pt*)&g_friends[i])->a == (int)g_lastSelKind && ((const Pt*)&g_friends[i])->b == (int)g_lastSelId) ? 0xffc832c8 : 0xff32c832;   // selected / friend
                ImGui::PushStyleColor(ImGuiCol_Text, col);
                ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, ((const Pt*)&g_friends[i])->a, ((const Pt*)&g_friends[i])->b));  // 0x1000dc54
                ImGui::PopStyleColor();
            }
            ImGui::TreePop();
        }

        for (size_t i = 0; i < g_curMobs.size(); ++i) {                          // DAT_1005c228..c22c, Wrapper*
            // Round 155: the self test as aimbot_search's 64-bit read >> 32, before id0/kind0 (low half = id in esi, high =
            // mov eax,esi; sar eax,1Fh as the original; `id == playerId` gave cdq, and after the declarations it called _allshr).
            if ((*reinterpret_cast<const long long*>(g_curMobs[i]) >> 32) == playerId) continue;
            int id0 = g_curMobs[i]->id, kind0 = g_curMobs[i]->kind;
            if (seen.count(std::bit_cast<unsigned long long>(Pt{ kind0, id0 }))) continue;
            seen.insert(std::bit_cast<unsigned long long>(Pt{ kind0, id0 }));
            ImGui::PushStyleColor(7, IM_COL32(25, 150, 25, 255));      // green "add" button
            bool add = ImGui::Button(("[+]##add" + std::to_string(i)).c_str(), ImVec2(0, 0));
            if (add) g_friends.push_back(std::bit_cast<unsigned long long>(Pt{ g_curMobs[i]->kind, g_curMobs[i]->id }));
            // round 94: no PopStyleColor here - the original never pops the green button colour (author bug; only the
            // coloured name below is popped: one ColorStack decrement per row, 0x1000e191)
            ImGui::SameLine();
            ObjRef r = g_curMobs[i]->ref; int kind = g_curMobs[i]->kind, id = r.id;   // round 92: re-read after the add button, kept in locals
            if (kind == (int)g_lastSelKind && id == (int)g_lastSelId) { ImGui::PushStyleColor(ImGuiCol_Text, 0xffc832c8); ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
            else {
                // Round 156: the original's test-first order. Round 208 (prodsearch dm_new2): !g_safeguard goes to `plain` as in the
                // original (je 1000E1E5, with !type and SafeguardAllows); `plain` reads g_curMobs[i]->kind / ->id like the
                // coloured prints (with `kind, id` there LTCG swaps the [ebp-18h]/[ebp-1Ch] slot groups function-wide, round 156).
                if (!g_safeguard) goto plain;
                int* type = LookupObject(r);
                if (!type) goto plain;
                // Round 168: the original tests the flag positively first (its 0xFFA05A3C block falls into the shared
                // print). Pinned by inline_decisions.txt (EMULATION): with this order LTCG otherwise calls the font-size
                // string's dtor out of line (round 156 `ff`); the file keeps the control's DrawMainMenu decisions.
                // Round 186: the flagged print ends with its own `continue`. c2's FgTryCommonTailMerge merges the four
                // coloured prints INTO the first goto on the loop-latch label's reference list; a direct `continue`
                // enters that list in source order, ahead of the prints that reach the latch through coalesced
                // end-of-if labels, so the flagged print keeps the shared tail as in the original (its low-visibility
                // block then sits after P, the SafeguardAllows `jmp P` is long, and the length is the original's).
                if (AsTypeRec(type)->safeguardFlags & 0x30) { ImGui::PushStyleColor(ImGuiCol_Text, 0xffa05a3c); ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); continue; }
                else if (AsTypeRec(type)->minHealthLevel < 10) { ImGui::PushStyleColor(ImGuiCol_Text, 0xffffb496); ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
                else if (SafeguardAllows(r)) goto plain;
                else { ImGui::PushStyleColor(ImGuiCol_Text, 0xff643264); ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, g_curMobs[i]->kind, g_curMobs[i]->id)); ImGui::PopStyleColor(); }
            }
            continue;
        plain:
            ImGui::Text("%s", g_nameOfState(g_gameObjOn, g_gameObjOn, g_curMobs[i]->kind, g_curMobs[i]->id));
        }
        ImGui::End();
    }
    if (g_editHotkeys_9) {                                                      // DAT_1005be69
        ImGui::Begin("Hotkeys", &g_editHotkeys_9, 0x62);
        for (Hotkey* const& r : g_bHotkeyList) r->DrawEditor(g_bCfg.path.c_str());   // FUN_100074e0 (thiscall: record, config path); round 208: by const reference (the clip-rect push_back's [ecx+eax*8] in the window prologue follows)
        ImGui::End();
    }
}

