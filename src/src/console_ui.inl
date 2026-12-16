void DrawConsole(bool* open) { g_console.Draw("Console", open); }          // inlined into DrawMainMenu -> FUN_10002db0

// FUN_10002db0
void AppConsole::Draw(const char* title, bool* p_open) {
    ImGui::SetNextWindowSize(ImVec2(520, 600), ImGuiCond_FirstUseEver);   // 0x44020000 x 0x44160000, cond flag 2 (+0x1c6c = 4 -> Always?)
    if (!ImGui::Begin(title, p_open)) { ImGui::End(); return; }

    if (ImGui::BeginPopupContextItem()) {                  // 10021a50
        if (ImGui::MenuItem("Close Console")) *p_open = false;
        ImGui::EndPopup();                                 // 10021a00
    }
    // "Clear" button drawn with ItemFlags override (+0x1554 temporarily zeroed, flags 0x8000 = ImGuiButtonFlags?)
    bool clearPressed = ImGui::SmallButton("Clear");       // FUN_100384f0 with flags 0x8000
    if (clearPressed) ClearLog();
    ImGui::SameLine();                                     // 10020940
    bool copy = ImGui::SmallButton("Copy");                // literal at 0x1004a6e8 (verified: "Copy")
    ImGui::Separator();                                    // inlined: SeparatorEx 100397c0 unless SkipItems (demo order)
    if (ImGui::BeginPopup("Options")) {                    // 10021980
        ImGui::Checkbox("Auto-scroll", &AutoScroll);
        ImGui::EndPopup();
    }
    if (ImGui::Button("Options")) ImGui::OpenPopup("Options");   // FUN_10021550
    ImGui::SameLine();
    Filter.Draw("Filter (\"incl,-excl\") (\"error\")", 180);     // 1003caf0, width 0x1xx; Build() on change (100162e0)

    ImGui::Separator();
    // Demo shape: BeginChild's result is not tested (1001b2c0, size (0,0): the footer reserve went with the input line).
    ImGui::BeginChild("ScrollingRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
    {
        if (ImGui::BeginPopupContextWindow()) {             // 10021ba0
            if (ImGui::Selectable("Clear")) ClearLog();     // FUN_10040540
            ImGui::EndPopup();
        }
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1));   // (0x40800000, 0x3f800000)
        if (copy) ImGui::LogToClipboard();                  // FUN_10025660, only when not already logging
        for (int i = 0; i < Items.Size; i++) {
            const char* item = Items[i];
            if (!Filter.PassFilter(item)) continue;
            bool hasColor = false; ImVec4 color;
            // colours read from .rdata 0x10056d80 / 0x10056d90 (verified): error red, info orange
            if (strstr(item, "[error]"))      { color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f); hasColor = true; }
            else if (strstr(item, "[info]"))  { color = ImVec4(1.0f, 0.8f, 0.6f, 1.0f); hasColor = true; }
            if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextWrapped(item);                       // FUN_10037eb0 = TextWrapped (variadic, out of line; round 64: was
                                                            // TextUnformatted). The item is used as the format string, as in the original.
            if (hasColor) ImGui::PopStyleColor();
        }
        if (copy) ImGui::LogFinish();                       // FUN_100256c0
        if (ScrollToBottom || (AutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()))
            ImGui::SetScrollHereY(1.0f);
        ScrollToBottom = false;
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
    ImGui::End();
}

