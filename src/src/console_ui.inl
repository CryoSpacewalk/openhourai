// Returns "[HH:MM:SS.mmm]" (dangling SSO c_str() matches original binary).
const char* Timestamp() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmv;
    localtime_s(&tmv, &t);
    std::ostringstream oss;
    oss << "[" << std::put_time(&tmv, "%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << ms.count() << "]";
    return oss.str().c_str();
}

void RollingAvg::Add(double v) {
    samples.push_back(v);
    sum += v;
    if (samples.size() > maxSamples) {
        sum -= samples.front();
        samples.pop_front();
    }
}

void AppConsole::ClearLog() {
    for (int i = 0; i < Items.Size; i++) free(Items[i]);
    Items.clear();
}

void AppConsole::AddLog(const char* fmt, ...) {
    char buf[1024];
    va_list args; va_start(args, fmt);
    _vsnprintf(buf, sizeof buf, fmt, args); buf[sizeof buf - 1] = 0;
    va_end(args);
    char* dup = Strdup(buf); Items.push_back(dup);
}

inline AppConsole::AppConsole() : Filter("-[info]") {
    ClearLog();
    memset(InputBuf, 0, sizeof(InputBuf));
    AutoScroll = true;
    ScrollToBottom = false;
}

void DrawConsole(bool* open) { g_console.Draw("Console", open); }

void AppConsole::Draw(const char* title, bool* p_open) {
    ImGui::SetNextWindowSize(ImVec2(520, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title, p_open)) { ImGui::End(); return; }

    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Close Console")) *p_open = false;
        ImGui::EndPopup();
    }
    bool clearPressed = ImGui::SmallButton("Clear");
    if (clearPressed) ClearLog();
    ImGui::SameLine();
    bool copy = ImGui::SmallButton("Copy");
    ImGui::Separator();
    if (ImGui::BeginPopup("Options")) {
        ImGui::Checkbox("Auto-scroll", &AutoScroll);
        ImGui::EndPopup();
    }
    if (ImGui::Button("Options")) ImGui::OpenPopup("Options");
    ImGui::SameLine();
    Filter.Draw("Filter (\"incl,-excl\") (\"error\")", 180);

    ImGui::Separator();
    ImGui::BeginChild("ScrollingRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
    {
        if (ImGui::BeginPopupContextWindow()) {
            if (ImGui::Selectable("Clear")) ClearLog();
            ImGui::EndPopup();
        }
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1));
        if (copy) ImGui::LogToClipboard();
        for (int i = 0; i < Items.Size; i++) {
            const char* item = Items[i];
            if (!Filter.PassFilter(item)) continue;
            bool hasColor = false; ImVec4 color;
            if (strstr(item, "[error]"))      { color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f); hasColor = true; }
            else if (strstr(item, "[info]"))  { color = ImVec4(1.0f, 0.8f, 0.6f, 1.0f); hasColor = true; }
            if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextWrapped(item);
            if (hasColor) ImGui::PopStyleColor();
        }
        if (copy) ImGui::LogFinish();
        if (ScrollToBottom || (AutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()))
            ImGui::SetScrollHereY(1.0f);
        ScrollToBottom = false;
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
    ImGui::End();
}

