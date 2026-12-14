#include "imcore/window_icon.h"

#include <cstdint>
#include <vector>

#include <SDL3/SDL.h>

#include "imcore/icon_manager.h"

namespace imcore {

bool TrySetSdlWindowIcon(SDL_Window* window, const char* png_path) {
    if (window == nullptr || png_path == nullptr) {
        return false;
    }

    std::vector<uint8_t> pixels;
    int width = 0;
    int height = 0;
    if (!load_icon_rgba_from_file(png_path, &pixels, &width, &height)) {
        return false;
    }

    SDL_Surface* icon_surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, pixels.data(), width * 4);
    if (icon_surface == nullptr) {
        return false;
    }

    SDL_SetWindowIcon(window, icon_surface);
    SDL_DestroySurface(icon_surface);
    return true;
}

} // namespace imcore
