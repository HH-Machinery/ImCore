#pragma once

#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

struct SDL_Window;

class AboutWindow {
    public:
        struct AboutWindowResult {};

        void SetVersionLines(std::vector<std::pair<std::string, std::string>> lines);

        void SetOpen(bool open);
        bool IsOpen() const;
        AboutWindowResult Render(SDL_Window* parent_window);

    private:
        std::vector<std::pair<std::string, std::string>> version_lines_;
        bool open_ = false;
};
