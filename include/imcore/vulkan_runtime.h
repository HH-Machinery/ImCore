#pragma once

#include <cstdint>

#include "imgui.h"
#include "imgui_impl_vulkan.h"

struct SDL_Window;

namespace imcore {
    namespace runtime {

        struct VulkanAppInfo {
            const char* application_name = "ImCore Application";
            uint32_t application_version = VK_MAKE_VERSION(0, 1, 0);
            const char* engine_name = "ImCore";
            uint32_t engine_version = VK_MAKE_VERSION(0, 1, 0);
        };

        const char* VkResultName(VkResult err);
        void CheckVkResult(VkResult err);

        void SetupVulkan(ImVector<const char*> instance_extensions, const VulkanAppInfo& app_info = VulkanAppInfo());
        bool CreateWindowSurface(SDL_Window* window, VkSurfaceKHR* out_surface);
        void SetupVulkanWindow(ImGui_ImplVulkanH_Window* wd, VkSurfaceKHR surface, int width, int height);
        void RebuildSwapchainIfNeeded(ImGui_ImplVulkanH_Window* wd, int fb_width, int fb_height);
        void RequestSwapchainRebuild();
        void FrameRender(ImGui_ImplVulkanH_Window* wd, ImDrawData* draw_data);
        void FramePresent(ImGui_ImplVulkanH_Window* wd);
        void CleanupVulkanWindow(ImGui_ImplVulkanH_Window* wd);
        void CleanupVulkan();

        void SetVSyncEnabled(bool enabled);
        bool IsVSyncEnabled();
        void RequestViewportPresentModeRefresh();
        void RefreshPlatformViewportPresentModes();

        ImGui_ImplVulkanH_Window* GetMainWindowData();
        uint32_t GetMinImageCount();

        VkAllocationCallbacks* GetAllocator();
        VkInstance GetInstance();
        VkPhysicalDevice GetPhysicalDevice();
        VkDevice GetDevice();
        uint32_t GetQueueFamily();
        VkQueue GetQueue();
        VkPipelineCache GetPipelineCache();
        VkDescriptorPool GetDescriptorPool();

        bool IsVulkanFatal();
        VkResult GetVulkanLastError();

    } // namespace runtime
} // namespace imcore
