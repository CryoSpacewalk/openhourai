#include "core/console.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace {

char* Strdup(const char* s) {
    const size_t len = std::strlen(s) + 1;
    void* buf = std::malloc(len);
    if (!buf) return nullptr;
    return static_cast<char*>(std::memcpy(buf, s, len));
}

} // namespace

AppConsole g_console;

const char* Timestamp() {
    thread_local char buf[32];
    const auto now = std::chrono::system_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmv{};
    localtime_s(&tmv, &t);
    std::snprintf(buf, sizeof(buf), "[%02d:%02d:%02d.%03lld]",
                  tmv.tm_hour, tmv.tm_min, tmv.tm_sec, static_cast<long long>(ms.count()));
    return buf;
}

AppConsole::AppConsole()
    : Filter("-[info]"), AutoScroll(true), ScrollToBottom(false) {}

void AppConsole::ClearLog() {
    std::lock_guard<std::mutex> lock(Mutex);
    for (int i = 0; i < Items.Size; i++)
        std::free(Items[i]);
    Items.clear();
}

void AppConsole::AddLog(const char* fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    buf[sizeof(buf) - 1] = '\0';
    va_end(args);

    char* dup = Strdup(buf);
    if (!dup) return;

    std::lock_guard<std::mutex> lock(Mutex);
    Items.push_back(dup);
}

void DrawConsole(bool* open) {
    g_console.Draw("Console", open);
}

void AppConsole::Draw(const char* title, bool* p_open) {
    ImGui::SetNextWindowSize(ImVec2(520, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title, p_open)) {
        ImGui::End();
        return;
    }

    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Close Console")) *p_open = false;
        ImGui::EndPopup();
    }
    if (ImGui::SmallButton("Clear")) ClearLog();
    ImGui::SameLine();
    const bool copy = ImGui::SmallButton("Copy");
    ImGui::Separator();
    if (ImGui::BeginPopup("Options")) {
        ImGui::Checkbox("Auto-scroll", &AutoScroll);
        ImGui::EndPopup();
    }
    if (ImGui::Button("Options")) ImGui::OpenPopup("Options");
    ImGui::SameLine();
    Filter.Draw("Filter (\"incl,-excl\") (\"error\")", 180);

    ImGui::Separator();
    ImGui::BeginChild("ScrollingRegion", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    {
        if (ImGui::BeginPopupContextWindow()) {
            if (ImGui::Selectable("Clear")) ClearLog();
            ImGui::EndPopup();
        }
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1));
        if (copy) ImGui::LogToClipboard();

        {
            std::lock_guard<std::mutex> lock(Mutex);
            for (int i = 0; i < Items.Size; i++) {
                const char* item = Items[i];
                if (!Filter.PassFilter(item)) continue;
                bool hasColor = false;
                ImVec4 color;
                if (std::strstr(item, "[error]")) {
                    color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
                    hasColor = true;
                } else if (std::strstr(item, "[info]")) {
                    color = ImVec4(1.0f, 0.8f, 0.6f, 1.0f);
                    hasColor = true;
                }
                if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
                ImGui::TextWrapped("%s", item);
                if (hasColor) ImGui::PopStyleColor();
            }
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
