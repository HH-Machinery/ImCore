#include "imcore/application.h"

#include <string>

#include <SDL3/SDL_vulkan.h>

#include "imgui_impl_sdl3.h"
#include "imgui_impl_vulkan.h"

#include "imcore/window_icon.h"
#include "imcore/window_mode.h"

namespace imcore {

void ShowFatalError(const char* title, const char* details) {
    const std::string message = (details != nullptr && details[0] != '\0')
        ? std::string(details)
        : std::string("No error message was provided.");
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message.c_str(), nullptr);
}

ImGuiID DrawMainDockspace(const char* window_name, const char* dockspace_name) {
    const ImGuiViewport* main_viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(main_viewport->WorkPos);
    ImGui::SetNextWindowSize(main_viewport->WorkSize);
    ImGui::SetNextWindowViewport(main_viewport->ID);

    ImGuiWindowFlags host_flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse;
    host_flags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
    ImGui::Begin(window_name, nullptr, host_flags);
    const ImGuiID dockspace_id = ImGui::GetID(dockspace_name);
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    ImGui::End();
    return dockspace_id;
}

Application::~Application() {
    Shutdown();
}

bool Application::Init(const AppConfig& config) {
    config_ = config;
    const std::string startup_error_title = config_.title + " startup error";

    runtime::SetVSyncEnabled(config_.vsync_enabled);

    if (!SDL_Init(config_.sdl_init_flags | SDL_INIT_VIDEO)) {
        ShowFatalError(startup_error_title.c_str(), SDL_GetError());
        return false;
    }

    const SDL_WindowFlags window_flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE;
    window_ = SDL_CreateWindow(config_.title.c_str(), config_.window_width, config_.window_height, window_flags);
    if (window_ == nullptr) {
        ShowFatalError(startup_error_title.c_str(), SDL_GetError());
        SDL_Quit();
        return false;
    }

    SDL_SetWindowPosition(window_, config_.window_x, config_.window_y);
    ApplyWindowMode(window_, config_.window_mode);
    if (!config_.window_icon_path.empty()) {
        TrySetSdlWindowIcon(window_, config_.window_icon_path.c_str());
    }

    ImVector<const char*> instance_extensions;
    Uint32 sdl_extensions_count = 0;
    const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_extensions_count);
    if (sdl_extensions == nullptr || sdl_extensions_count == 0) {
        ShowFatalError(startup_error_title.c_str(), "Failed to query SDL Vulkan instance extensions.");
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        SDL_Quit();
        return false;
    }
    for (Uint32 n = 0; n < sdl_extensions_count; n++) {
        instance_extensions.push_back(sdl_extensions[n]);
    }

    runtime::SetupVulkan(instance_extensions, config_.vulkan_app_info);

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!runtime::CreateWindowSurface(window_, &surface)) {
        ShowFatalError(startup_error_title.c_str(), "Failed to create Vulkan surface.");
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        runtime::CleanupVulkan();
        SDL_Quit();
        return false;
    }

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window_, &width, &height);
    ImGui_ImplVulkanH_Window* wd = runtime::GetMainWindowData();
    runtime::SetupVulkanWindow(wd, surface, width, height);
    SDL_ShowWindow(window_);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    imgui_ini_path_ = config_.imgui_ini_path;
    io.IniFilename = imgui_ini_path_.empty() ? nullptr : imgui_ini_path_.c_str();

    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    if (config_.enable_viewports) {
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    }
    if (config_.enable_keyboard_navigation) {
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    }
    if (config_.enable_gamepad_navigation) {
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    }

    if (config_.on_imgui_context_created) {
        config_.on_imgui_context_created();
    }

    ImGui_ImplSDL3_InitForVulkan(window_);

    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = runtime::GetInstance();
    init_info.PhysicalDevice = runtime::GetPhysicalDevice();
    init_info.Device = runtime::GetDevice();
    init_info.QueueFamily = runtime::GetQueueFamily();
    init_info.Queue = runtime::GetQueue();
    init_info.PipelineCache = runtime::GetPipelineCache();
    init_info.DescriptorPool = runtime::GetDescriptorPool();
    init_info.MinImageCount = runtime::GetMinImageCount();
    init_info.ImageCount = wd->ImageCount;
    init_info.Allocator = runtime::GetAllocator();
    init_info.ApiVersion = VK_API_VERSION_1_1;
    init_info.MinAllocationSize = 1024 * 1024;
    init_info.PipelineInfoMain.RenderPass = wd->RenderPass;
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.CheckVkResultFn = runtime::CheckVkResult;
    ImGui_ImplVulkan_Init(&init_info);

    last_frame_ticks_ = SDL_GetTicks();
    done_ = false;
    showed_vulkan_fatal_message_ = false;
    initialized_ = true;
    return true;
}

bool Application::BeginFrame() {
    ImGuiIO& io = ImGui::GetIO();
    const bool viewports_enabled = (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0;

    while (!done_) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (config_.on_event) {
                config_.on_event(event);
            }

            const bool quit_requested = event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window_));
            if (quit_requested) {
                if (config_.on_quit_requested) {
                    config_.on_quit_requested();
                }
                done_ = true;
            }
        }
        if (done_) {
            break;
        }

        main_window_minimized_ = (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED) != 0;
        if (main_window_minimized_ && !viewports_enabled) {
            SDL_Delay(10);
            continue;
        }

        if (!main_window_minimized_) {
            int fb_width = 0;
            int fb_height = 0;
            SDL_GetWindowSizeInPixels(window_, &fb_width, &fb_height);
            runtime::RebuildSwapchainIfNeeded(runtime::GetMainWindowData(), fb_width, fb_height);
        }

        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        return true;
    }

    return false;
}

void Application::EndFrame(int target_fps) {
    ImGuiIO& io = ImGui::GetIO();

    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    const bool draw_data_empty = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);

    ImGui_ImplVulkanH_Window* wd = runtime::GetMainWindowData();
    wd->ClearValue.color.float32[0] = clear_color_.x * clear_color_.w;
    wd->ClearValue.color.float32[1] = clear_color_.y * clear_color_.w;
    wd->ClearValue.color.float32[2] = clear_color_.z * clear_color_.w;
    wd->ClearValue.color.float32[3] = clear_color_.w;
    if (!draw_data_empty && !main_window_minimized_) {
        runtime::FrameRender(wd, draw_data);
        runtime::FramePresent(wd);
    }

    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
        runtime::RefreshPlatformViewportPresentModes();
        ImGui::RenderPlatformWindowsDefault();
    }

    if (runtime::IsVulkanFatal() && !showed_vulkan_fatal_message_) {
        const VkResult last_error = runtime::GetVulkanLastError();
        const std::string fatal_message = std::string("Vulkan fatal error: ") + runtime::VkResultName(last_error)
            + " (" + std::to_string(static_cast<int>(last_error)) + ")";
        ShowFatalError((config_.title + " Vulkan error").c_str(), fatal_message.c_str());
        showed_vulkan_fatal_message_ = true;
        done_ = true;
    }

    if (target_fps > 0) {
        const Uint64 elapsed_ms = SDL_GetTicks() - last_frame_ticks_;
        const Uint64 target_frame_ms = 1000ULL / static_cast<Uint64>(target_fps);
        if (elapsed_ms < target_frame_ms) {
            SDL_Delay(static_cast<Uint32>(target_frame_ms - elapsed_ms));
        }
    }
    last_frame_ticks_ = SDL_GetTicks();
}

void Application::WaitIdle() {
    if (!initialized_) {
        return;
    }

    const VkResult err = vkDeviceWaitIdle(runtime::GetDevice());
    if (err != VK_SUCCESS && err != VK_ERROR_DEVICE_LOST) {
        runtime::CheckVkResult(err);
    }
}

void Application::Shutdown() {
    if (!initialized_) {
        return;
    }

    WaitIdle();

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    if (config_.on_imgui_context_destroying) {
        config_.on_imgui_context_destroying();
    }
    ImGui::DestroyContext();

    runtime::CleanupVulkanWindow(runtime::GetMainWindowData());
    runtime::CleanupVulkan();

    SDL_DestroyWindow(window_);
    window_ = nullptr;
    SDL_Quit();
    initialized_ = false;
}

WindowState Application::GetWindowState() const {
    WindowState state;
    if (window_ == nullptr) {
        return state;
    }

    SDL_GetWindowPosition(window_, &state.x, &state.y);
    SDL_GetWindowSize(window_, &state.width, &state.height);
    state.mode = GetWindowModeFromFlags(SDL_GetWindowFlags(window_));
    return state;
}

bool Application::LoadIconTexture(const char* path, IconTexture* texture) const {
    return load_icon_texture_from_file(
        path,
        runtime::GetPhysicalDevice(),
        runtime::GetDevice(),
        runtime::GetQueueFamily(),
        runtime::GetQueue(),
        runtime::GetAllocator(),
        texture);
}

void Application::DestroyIconTexture(IconTexture* texture) const {
    destroy_icon_texture(runtime::GetDevice(), runtime::GetAllocator(), texture);
}

} // namespace imcore
