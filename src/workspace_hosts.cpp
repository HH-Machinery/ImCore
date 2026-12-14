#include "imcore/workspace_hosts.h"

#include <algorithm>
#include <cstdint>
#include <sstream>

#include <SDL3/SDL.h>

#include "imcore/window_mode.h"

namespace imcore {

namespace {

std::string trim_copy(const std::string& value) {
    const std::string ws = " \t\r\n";
    const size_t start = value.find_first_not_of(ws);
    if (start == std::string::npos) {
        return std::string();
    }
    const size_t end = value.find_last_not_of(ws);
    return value.substr(start, end - start + 1);
}

SDL_Window* get_sdl_window_from_viewport(const ImGuiViewport* viewport) {
    if (viewport == nullptr) {
        return nullptr;
    }

    const SDL_WindowID window_id = static_cast<SDL_WindowID>(reinterpret_cast<intptr_t>(viewport->PlatformHandle));
    if (window_id == 0) {
        return nullptr;
    }

    return SDL_GetWindowFromID(window_id);
}

void configure_host_window_class(ImGuiWindowClass* window_class, int mode) {
    *window_class = ImGuiWindowClass();
    window_class->ParentViewportId = 0;
    window_class->ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
    window_class->ViewportFlagsOverrideClear = ImGuiViewportFlags_NoDecoration | ImGuiViewportFlags_NoTaskBarIcon;
    if (mode == static_cast<int>(WindowMode::BorderlessWindowed) || mode == static_cast<int>(WindowMode::Fullscreen)) {
        window_class->ViewportFlagsOverrideSet |= ImGuiViewportFlags_NoDecoration;
    }
    if (mode == static_cast<int>(WindowMode::Fullscreen)) {
        window_class->ViewportFlagsOverrideSet |= ImGuiViewportFlags_NoTaskBarIcon;
    }
}

} // namespace

WorkspaceHostManager::WorkspaceHostManager(WorkspaceHostOptions options)
    : options_(std::move(options)) {}

bool WorkspaceHostManager::ParseStates(const std::string& value, std::vector<State>* out_states) {
    if (out_states == nullptr) {
        return false;
    }

    out_states->clear();
    if (value.empty()) {
        return true;
    }

    std::istringstream stream(value);
    std::string token;
    while (std::getline(stream, token, ',')) {
        token = trim_copy(token);
        if (token.empty()) {
            continue;
        }

        const size_t colon = token.find(':');
        if (colon == std::string::npos) {
            try {
                const int id = std::stoi(token);
                if (id > 0) {
                    out_states->push_back({id, 0, true});
                }
            } catch (...) {
                return false;
            }
            continue;
        }

        const std::string id_text = trim_copy(token.substr(0, colon));
        const std::string mode_and_limit_text = trim_copy(token.substr(colon + 1));
        const size_t second_colon = mode_and_limit_text.find(':');
        const std::string mode_text = second_colon == std::string::npos
            ? mode_and_limit_text
            : mode_and_limit_text.substr(0, second_colon);
        const std::string limiter_text = second_colon == std::string::npos
            ? std::string()
            : trim_copy(mode_and_limit_text.substr(second_colon + 1));
        try {
            const int id = std::stoi(id_text);
            const int mode = ClampWindowMode(std::stoi(mode_text));
            bool limiter_enabled = true;
            if (!limiter_text.empty()) {
                limiter_enabled = (std::stoi(limiter_text) != 0);
            }
            if (id > 0) {
                out_states->push_back({id, mode, limiter_enabled});
            }
        } catch (...) {
            return false;
        }
    }

    return true;
}

std::string WorkspaceHostManager::FormatStates(const std::vector<State>& states) {
    std::ostringstream stream;
    for (size_t index = 0; index < states.size(); ++index) {
        if (index > 0) {
            stream << ',';
        }
        stream << states[index].id << ':' << states[index].mode_index << ':' << (states[index].fps_limiter_enabled ? 1 : 0);
    }
    return stream.str();
}

std::string WorkspaceHostManager::FormatIds(const std::vector<State>& states) {
    std::ostringstream stream;
    for (size_t index = 0; index < states.size(); ++index) {
        if (index > 0) {
            stream << ',';
        }
        stream << states[index].id;
    }
    return stream.str();
}

void WorkspaceHostManager::Load(const std::string& states_text, const std::string& legacy_ids_text) {
    persisted_states_text_ = states_text;
    persisted_ids_text_ = legacy_ids_text;
    hosts_.clear();

    if (!ParseStates(states_text, &states_)) {
        states_.clear();
    }
    if (states_.empty() && !legacy_ids_text.empty()) {
        std::vector<State> legacy_states;
        std::istringstream ids_stream(legacy_ids_text);
        std::string id_text;
        while (std::getline(ids_stream, id_text, ',')) {
            id_text = trim_copy(id_text);
            if (id_text.empty()) {
                continue;
            }
            try {
                const int id = std::stoi(id_text);
                if (id > 0) {
                    legacy_states.push_back({id, 0, true});
                }
            } catch (...) {
                continue;
            }
        }
        states_ = std::move(legacy_states);
    }
}

int WorkspaceHostManager::AllocateId() const {
    int id = 1;
    while (true) {
        const bool in_use = std::any_of(states_.begin(), states_.end(), [id](const State& state) {
            return state.id == id;
        });
        if (!in_use) {
            return id;
        }
        ++id;
    }
}

WorkspaceHostManager::Host WorkspaceHostManager::CreateHost(const State& state, const ImVec2& anchor_pos, const ImVec2& anchor_size) const {
    Host host;
    host.id = state.id;
    host.title = options_.window_title_prefix + " " + std::to_string(state.id);
    host.dockspace_name = options_.dockspace_prefix + std::to_string(state.id);
    host.initial_pos = ImVec2(anchor_pos.x + 96.0f * static_cast<float>(state.id), anchor_pos.y + 96.0f * static_cast<float>(state.id));
    host.initial_size = ImVec2(anchor_size.x * 0.75f, anchor_size.y * 0.75f);
    host.mode_index = ClampWindowMode(state.mode_index);
    host.fps_limiter_enabled = state.fps_limiter_enabled;
    host.open = true;
    return host;
}

int WorkspaceHostManager::AddHost(const ImVec2& anchor_pos, const ImVec2& anchor_size) {
    const State state = {AllocateId(), static_cast<int>(WindowMode::Windowed), true};
    states_.push_back(state);
    hosts_.push_back(CreateHost(state, anchor_pos, anchor_size));
    return state.id;
}

void WorkspaceHostManager::RenderHost(Host& host, const ImVec2& anchor_pos, const ImVec2& anchor_size) {
    const int mode = ClampWindowMode(host.mode_index);
    ImGuiWindowFlags host_flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_MenuBar;
    host_flags |= ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNavFocus;

    ImGuiWindowClass window_class;
    configure_host_window_class(&window_class, mode);
    ImGui::SetNextWindowClass(&window_class);

    if (mode == static_cast<int>(WindowMode::BorderlessWindowed)) {
        host_flags |= ImGuiWindowFlags_NoTitleBar;
    }
    if (mode == static_cast<int>(WindowMode::Fullscreen)) {
        host_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
        ImGui::SetNextWindowPos(anchor_pos, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(anchor_size, ImGuiCond_FirstUseEver);
    } else {
        ImGui::SetNextWindowPos(host.initial_pos, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(host.initial_size, ImGuiCond_FirstUseEver);
    }

    ImGui::Begin(host.title.c_str(), &host.open, host_flags);
    const ImGuiViewport* window_viewport = ImGui::GetWindowViewport();
    if (window_viewport != nullptr && window_viewport != ImGui::GetMainViewport()) {
        SDL_Window* native_window = get_sdl_window_from_viewport(window_viewport);
        if (native_window != nullptr) {
            host.native_window = native_window;
            if (host.native_window_applied_mode != mode) {
                ApplyWindowMode(native_window, mode);
                host.native_window_applied_mode = mode;
            }
        }
    }
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu(options_.menu_label.c_str())) {
            if (ImGui::MenuItem("Windowed", nullptr, mode == static_cast<int>(WindowMode::Windowed))) {
                host.mode_index = static_cast<int>(WindowMode::Windowed);
            }
            if (ImGui::MenuItem("Borderless Windowed", nullptr, mode == static_cast<int>(WindowMode::BorderlessWindowed))) {
                host.mode_index = static_cast<int>(WindowMode::BorderlessWindowed);
            }
            if (ImGui::MenuItem("Fullscreen", nullptr, mode == static_cast<int>(WindowMode::Fullscreen))) {
                host.mode_index = static_cast<int>(WindowMode::Fullscreen);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Maximize Window") && host.native_window != nullptr) {
                SDL_MaximizeWindow(host.native_window);
            }
            if (ImGui::MenuItem("Restore Window") && host.native_window != nullptr) {
                SDL_RestoreWindow(host.native_window);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Disable FPS Limiter", nullptr, !host.fps_limiter_enabled)) {
                host.fps_limiter_enabled = !host.fps_limiter_enabled;
            }
            if (options_.draw_extra_menu_items) {
                ImGui::Separator();
                options_.draw_extra_menu_items(host.id);
            }
            if (ImGui::MenuItem("Close Workspace Window")) {
                host.open = false;
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
    host.focused_this_frame = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    host.hovered_this_frame = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    const ImGuiID dockspace_id = ImGui::GetID(host.dockspace_name.c_str());
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    ImGui::End();
}

bool WorkspaceHostManager::Render(const ImVec2& anchor_pos, const ImVec2& anchor_size) {
    for (const State& state : states_) {
        const bool already_tracked = std::any_of(hosts_.begin(), hosts_.end(), [&state](const Host& host) {
            return host.id == state.id;
        });
        if (!already_tracked) {
            hosts_.push_back(CreateHost(state, anchor_pos, anchor_size));
        }
    }

    for (Host& host : hosts_) {
        RenderHost(host, anchor_pos, anchor_size);
    }

    hosts_.erase(std::remove_if(hosts_.begin(), hosts_.end(), [](const Host& host) {
        return !host.open;
    }), hosts_.end());

    std::vector<State> current_states;
    current_states.reserve(hosts_.size());
    for (const Host& host : hosts_) {
        current_states.push_back({host.id, ClampWindowMode(host.mode_index), host.fps_limiter_enabled});
    }

    bool changed = false;
    const std::string states_text = FormatStates(current_states);
    const std::string ids_text = FormatIds(current_states);
    if (states_text != persisted_states_text_ || ids_text != persisted_ids_text_) {
        states_ = std::move(current_states);
        persisted_states_text_ = states_text;
        persisted_ids_text_ = ids_text;
        changed = true;
    }

    for (const Host& host : hosts_) {
        for (State& state : states_) {
            if (state.id == host.id) {
                state.mode_index = ClampWindowMode(host.mode_index);
                state.fps_limiter_enabled = host.fps_limiter_enabled;
                break;
            }
        }
    }

    return changed;
}

bool WorkspaceHostManager::AnyHostNeedsHighFps() const {
    return std::any_of(hosts_.begin(), hosts_.end(), [](const Host& host) {
        return !host.fps_limiter_enabled || host.focused_this_frame || host.hovered_this_frame;
    });
}

std::string WorkspaceHostManager::StatesText() const {
    return FormatStates(states_);
}

std::string WorkspaceHostManager::IdsText() const {
    return FormatIds(states_);
}

} // namespace imcore
