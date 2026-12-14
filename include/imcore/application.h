#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imcore/icon_manager.h"
#include "imcore/vulkan_runtime.h"

namespace imcore {

    struct AppConfig {
        std::string title = "ImCore Application";

        SDL_InitFlags sdl_init_flags = SDL_INIT_VIDEO;

        int window_width = 1280;
        int window_height = 720;
        int window_x = SDL_WINDOWPOS_CENTERED;
        int window_y = SDL_WINDOWPOS_CENTERED;
        int window_mode = 0;
        std::string window_icon_path;

        std::string imgui_ini_path;

        bool enable_viewports = false;
        bool enable_keyboard_navigation = true;
        bool enable_gamepad_navigation = true;
        bool vsync_enabled = true;

        runtime::VulkanAppInfo vulkan_app_info;

        std::function<void()> on_imgui_context_created;
        std::function<void()> on_imgui_context_destroying;
        std::function<void()> on_quit_requested;
        std::function<void(const SDL_Event&)> on_event;
    };

    struct WindowState {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;

        int mode = 0;
    };

    void ShowFatalError(const char* title, const char* details);


    ImGuiID DrawMainDockspace(const char* window_name, const char* dockspace_name);

    class Application {
        public:
            Application() = default;
            ~Application();
            Application(const Application&) = delete;
            Application& operator=(const Application&) = delete;

            bool Init(const AppConfig& config);

            bool BeginFrame();

            void EndFrame(int target_fps = 0);

            void RequestQuit() { done_ = true; }

            void WaitIdle();

            void Shutdown();

            void SetClearColor(const ImVec4& color) { clear_color_ = color; }

            SDL_Window* GetWindow() const { return window_; }
            ImGui_ImplVulkanH_Window* GetMainWindowData() const { return runtime::GetMainWindowData(); }
            WindowState GetWindowState() const;


            bool LoadIconTexture(const char* path, IconTexture* texture) const;
            void DestroyIconTexture(IconTexture* texture) const;

        private:
            AppConfig config_;
            SDL_Window* window_ = nullptr;
            ImVec4 clear_color_ = ImVec4(0.10f, 0.11f, 0.13f, 1.0f);
            std::string imgui_ini_path_;
            bool initialized_ = false;
            bool done_ = false;
            bool main_window_minimized_ = false;
            bool showed_vulkan_fatal_message_ = false;
            Uint32 last_frame_ticks_ = 0;
    };

} // namespace imcore
