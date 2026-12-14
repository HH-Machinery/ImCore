#pragma once

#include <functional>
#include <string>
#include <vector>

#include "imgui.h"

namespace imcore {

    class WindowRegistry {
        public:
            using RenderFn = std::function<void(const ImGuiIO&)>;

            template <typename Window>
            void AddWindow(const std::string& section, const std::string& submenu, const std::string& label, Window& window,
                        bool closed_by_close_all = true) {
                AddToggle(section, submenu, label, [&window]() { return window.IsOpen(); }, [&window](bool open) { window.SetOpen(open); },
                        closed_by_close_all);
            }

            void AddToggle(const std::string& section, const std::string& submenu, const std::string& label, std::function<bool()> is_open, std::function<void(bool)> set_open, bool closed_by_close_all = true);
            
            template <typename Window>
            
            void AddHiddenWindow(Window& window) {
                AddHiddenToggle([&window](bool open) { window.SetOpen(open); });
            }
            void AddHiddenToggle(std::function<void(bool)> set_open);

            void AddAction(const std::string& section, const std::string& label, std::function<void()> action);

            void AddCloseAllAction(const std::string& section, const std::string& label);

            void SetCloseAllHook(std::function<void()> hook);

            void AddRenderer(RenderFn render);
            void RenderAll(const ImGuiIO& io) const;

            void CloseAll() const;

            void DrawMenuContents() const;

        private:
            struct Entry {
                std::string section;
                std::string submenu;
                std::string label;
                std::function<bool()> is_open;
                std::function<void(bool)> set_open;
                std::function<void()> action;
                bool in_menu = true;
                bool closed_by_close_all = true;
                bool close_all_action = false;
            };

            void DrawEntry(const Entry& entry) const;

            std::vector<Entry> entries_;
            std::vector<RenderFn> renderers_;
            std::function<void()> close_all_hook_;
    };

} // namespace imcore
