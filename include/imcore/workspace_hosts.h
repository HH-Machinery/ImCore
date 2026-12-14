#pragma once

#include <functional>
#include <string>
#include <vector>

#include "imgui.h"

struct SDL_Window;

namespace imcore {

    struct WorkspaceHostOptions {
        std::string window_title_prefix = "Workspace Window";
        std::string dockspace_prefix = "ImCore_Workspace_Dockspace_";
        std::string menu_label = "Window";
        std::function<void(int host_id)> draw_extra_menu_items;
    };

    class WorkspaceHostManager {
        public:
            explicit WorkspaceHostManager(WorkspaceHostOptions options = WorkspaceHostOptions());

            void Load(const std::string& states_text, const std::string& legacy_ids_text);

            int AddHost(const ImVec2& anchor_pos, const ImVec2& anchor_size);

            bool Render(const ImVec2& anchor_pos, const ImVec2& anchor_size);

            bool AnyHostNeedsHighFps() const;

            std::string StatesText() const;
            std::string IdsText() const;
            size_t HostCount() const { return hosts_.size(); }

        private:
            struct State {
                int id = 0;
                int mode_index = 0;
                bool fps_limiter_enabled = true;
            };

            struct Host {
                int id = 0;
                std::string title;
                std::string dockspace_name;
                ImVec2 initial_pos = ImVec2(0.0f, 0.0f);
                ImVec2 initial_size = ImVec2(0.0f, 0.0f);
                int mode_index = 0;
                bool fps_limiter_enabled = true;
                bool focused_this_frame = false;
                bool hovered_this_frame = false;
                bool open = true;
                SDL_Window* native_window = nullptr;
                int native_window_applied_mode = -1;
            };

            static bool ParseStates(const std::string& value, std::vector<State>* out_states);
            static std::string FormatStates(const std::vector<State>& states);
            static std::string FormatIds(const std::vector<State>& states);

            int AllocateId() const;
            Host CreateHost(const State& state, const ImVec2& anchor_pos, const ImVec2& anchor_size) const;
            void RenderHost(Host& host, const ImVec2& anchor_pos, const ImVec2& anchor_size);

            WorkspaceHostOptions options_;
            std::vector<State> states_;
            std::vector<Host> hosts_;
            std::string persisted_states_text_;
            std::string persisted_ids_text_;
    };

} // namespace imcore
