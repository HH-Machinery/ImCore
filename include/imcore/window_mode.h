#pragma once

#include <cstdint>

struct SDL_Window;

namespace imcore {

    enum class WindowMode {
        Windowed = 0,
        BorderlessWindowed = 1,
        Fullscreen = 2,
    };

    int ClampWindowMode(int mode);
    const char* WindowModeLabel(int mode);

    void ApplyWindowMode(SDL_Window* window, int mode);

    int GetWindowModeFromFlags(uint64_t window_flags);

} // namespace imcore
