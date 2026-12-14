#include "imcore/about_window.h"

#include <SDL3/SDL.h>

void AboutWindow::SetVersionLines(std::vector<std::pair<std::string, std::string>> lines) {
    version_lines_ = std::move(lines);
}

void AboutWindow::SetOpen(bool open) {
    open_ = open;
}

bool AboutWindow::IsOpen() const {
    return open_;
}

AboutWindow::AboutWindowResult AboutWindow::Render(SDL_Window* parent_window) {
    AboutWindowResult result;
    if (!open_) {
        return result;
    }

    bool open_state = open_;
    ImGui::SetNextWindowSize(ImVec2(380.0f, 170.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("About", &open_state, ImGuiWindowFlags_NoDocking);

    for (const auto& line : version_lines_) {
        ImGui::Text("%s %s", line.first.c_str(), line.second.c_str());
    }

    ImGui::End();
    open_ = open_state;
    return result;
}