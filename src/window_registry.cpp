#include "imcore/window_registry.h"

#include <algorithm>

namespace imcore {

void WindowRegistry::AddToggle(const std::string& section, const std::string& submenu, const std::string& label,
                               std::function<bool()> is_open, std::function<void(bool)> set_open, bool closed_by_close_all) {
    Entry entry;
    entry.section = section;
    entry.submenu = submenu;
    entry.label = label;
    entry.is_open = std::move(is_open);
    entry.set_open = std::move(set_open);
    entry.closed_by_close_all = closed_by_close_all;
    entries_.push_back(std::move(entry));
}

void WindowRegistry::AddHiddenToggle(std::function<void(bool)> set_open) {
    Entry entry;
    entry.set_open = std::move(set_open);
    entry.in_menu = false;
    entries_.push_back(std::move(entry));
}

void WindowRegistry::AddAction(const std::string& section, const std::string& label, std::function<void()> action) {
    Entry entry;
    entry.section = section;
    entry.label = label;
    entry.action = std::move(action);
    entries_.push_back(std::move(entry));
}

void WindowRegistry::AddCloseAllAction(const std::string& section, const std::string& label) {
    Entry entry;
    entry.section = section;
    entry.label = label;
    entry.close_all_action = true;
    entries_.push_back(std::move(entry));
}

void WindowRegistry::SetCloseAllHook(std::function<void()> hook) {
    close_all_hook_ = std::move(hook);
}

void WindowRegistry::AddRenderer(RenderFn render) {
    renderers_.push_back(std::move(render));
}

void WindowRegistry::RenderAll(const ImGuiIO& io) const {
    for (const RenderFn& render : renderers_) {
        render(io);
    }
}

void WindowRegistry::CloseAll() const {
    for (const Entry& entry : entries_) {
        if (entry.set_open && entry.closed_by_close_all) {
            entry.set_open(false);
            entry.set_open(false);
        }
    }
    if (close_all_hook_) {
        close_all_hook_();
    }
}

void WindowRegistry::DrawEntry(const Entry& entry) const {
    if (entry.close_all_action) {
        if (ImGui::MenuItem(entry.label.c_str())) {
            CloseAll();
        }
    } else if (entry.action) {
        if (ImGui::MenuItem(entry.label.c_str())) {
            entry.action();
        }
    } else if (ImGui::MenuItem(entry.label.c_str(), nullptr, entry.is_open())) {
        entry.set_open(!entry.is_open());
    }
}

void WindowRegistry::DrawMenuContents() const {
    std::vector<std::string> sections;
    for (const Entry& entry : entries_) {
        if (entry.in_menu && std::find(sections.begin(), sections.end(), entry.section) == sections.end()) {
            sections.push_back(entry.section);
        }
    }

    for (const std::string& section : sections) {
        ImGui::Separator();
        ImGui::Text("%s:", section.c_str());
        ImGui::Separator();

        std::vector<std::string> drawn_submenus;
        for (const Entry& entry : entries_) {
            if (!entry.in_menu || entry.section != section) {
                continue;
            }

            if (entry.submenu.empty()) {
                DrawEntry(entry);
                continue;
            }

            if (std::find(drawn_submenus.begin(), drawn_submenus.end(), entry.submenu) != drawn_submenus.end()) {
                continue;
            }
            drawn_submenus.push_back(entry.submenu);

            if (ImGui::BeginMenu(entry.submenu.c_str())) {
                for (const Entry& submenu_entry : entries_) {
                    if (submenu_entry.in_menu && submenu_entry.section == section && submenu_entry.submenu == entry.submenu) {
                        DrawEntry(submenu_entry);
                    }
                }
                ImGui::EndMenu();
            }
        }
    }
}

} // namespace imcore
