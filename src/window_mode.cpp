#include "imcore/window_mode.h"

#include <algorithm>

#include <SDL3/SDL.h>

namespace imcore {

int ClampWindowMode(int mode) {
    return std::clamp(mode, 0, 2);
}

const char* WindowModeLabel(int mode) {
    switch (ClampWindowMode(mode)) {
        case static_cast<int>(WindowMode::BorderlessWindowed): return "Borderless Windowed";
        case static_cast<int>(WindowMode::Fullscreen): return "Fullscreen";
        default: return "Windowed";
    }
}

void ApplyWindowMode(SDL_Window* window, int mode) {
    if (window == nullptr) {
        return;
    }

    mode = ClampWindowMode(mode);
    if (mode == static_cast<int>(WindowMode::Fullscreen)) {
        SDL_SetWindowBordered(window, true);
        SDL_SetWindowFullscreen(window, true);
        return;
    }

    SDL_SetWindowFullscreen(window, false);
    SDL_SetWindowBordered(window, mode == static_cast<int>(WindowMode::Windowed));
}

int GetWindowModeFromFlags(uint64_t window_flags) {
    if ((window_flags & SDL_WINDOW_FULLSCREEN) != 0) {
        return static_cast<int>(WindowMode::Fullscreen);
    }
    if ((window_flags & SDL_WINDOW_BORDERLESS) != 0) {
        return static_cast<int>(WindowMode::BorderlessWindowed);
    }
    return static_cast<int>(WindowMode::Windowed);
}

} // namespace imcore
