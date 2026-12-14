#pragma once

struct SDL_Window;

namespace imcore {

    bool TrySetSdlWindowIcon(SDL_Window* window, const char* png_path);

} // namespace imcore
