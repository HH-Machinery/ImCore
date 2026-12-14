#pragma once

#include <string>

#include "imgui.h"

namespace imcore {

    struct NavbarStyle {
        enum class Layout {
            Menus,
            Buttons,
        };

        Layout layout = Layout::Menus;

        bool use_icons = false;
        float icon_scale = 1.0f;
        ImVec2 button_padding = ImVec2(4.0f, 3.0f);
    };

    struct NavItem {
        const char* id = "";
        const char* label = "";
        const char* tooltip = nullptr;
        ImTextureID icon = (ImTextureID)0;
        bool align_right = false;
        bool open_requested = false;
    };

    class Navbar {
        public:
            bool Begin(const NavbarStyle& style);
            void End();
            bool BeginDropdown(const NavItem& item);
            void EndDropdown();
            bool Button(const NavItem& item);
            float GetButtonHeight() const { return button_height_; }

        private:
            bool UseIcon(const NavItem& item) const;
            float IconSize() const;
            float DropdownArrowSlotWidth(float icon_size) const;
            float ItemWidth(const NavItem& item, bool dropdown) const;
            void PlaceItem(const NavItem& item, bool dropdown);
            void DrawDropdownArrow() const;
            bool DrawIconButton(const NavItem& item, bool dropdown);
            bool DrawTextButton(const NavItem& item, bool dropdown);
            void Tooltip(const NavItem& item) const;

            NavbarStyle style_;
            ImVec2 dropdown_padding_ = ImVec2(0.0f, 0.0f);
            float requested_icon_size_ = 16.0f;
            float button_height_ = 0.0f;
            float right_cursor_x_ = 0.0f;
            bool pushed_frame_padding_ = false;
            std::string popup_id_;
    };

} // namespace imcore
