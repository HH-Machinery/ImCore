#include "imcore/navbar.h"

#include <algorithm>

#include "imcore/icon_manager.h"

namespace imcore {

namespace {

constexpr float kMinBarButtonHeight = 18.0f;
constexpr float kMinIconSize = 12.0f;
constexpr float kMinDrawnIconSize = 10.0f;
constexpr float kDropdownArrowScale = 0.15f;
constexpr float kDropdownArrowMinSize = 3.0f;
constexpr float kDropdownExtraPaddingX = 3.0f;
constexpr float kMinArrowSlot = 5.0f;

float arrow_size_for_height(float item_height) {
    return (std::max)(item_height * kDropdownArrowScale, kDropdownArrowMinSize);
}

const char* tooltip_text(const NavItem& item) {
    return item.tooltip != nullptr ? item.tooltip : item.label;
}

} // namespace

bool Navbar::Begin(const NavbarStyle& style) {
    style_ = style;
    pushed_frame_padding_ = false;

    if (style_.layout == NavbarStyle::Layout::Buttons) {
        const ImGuiStyle& imgui_style = ImGui::GetStyle();
        requested_icon_size_ = 16.0f * style_.icon_scale;

        float bar_button_height = (std::max)(ImGui::GetFrameHeight(), requested_icon_size_ + style_.button_padding.y * 2.0f);
        bar_button_height = (std::max)(bar_button_height, kMinBarButtonHeight);

        const float frame_padding_y = (std::max)((bar_button_height - ImGui::GetFontSize()) * 0.5f, imgui_style.FramePadding.y);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(imgui_style.FramePadding.x, frame_padding_y));
        pushed_frame_padding_ = true;
    }

    if (!ImGui::BeginMainMenuBar()) {
        if (pushed_frame_padding_) {
            ImGui::PopStyleVar();
            pushed_frame_padding_ = false;
        }
        return false;
    }

    dropdown_padding_ = ImVec2(style_.button_padding.x + kDropdownExtraPaddingX, style_.button_padding.y);
    button_height_ = ImGui::GetFrameHeight();
    if (style_.layout == NavbarStyle::Layout::Buttons) {
        button_height_ = (std::max)(button_height_, requested_icon_size_ + style_.button_padding.y * 2.0f);
        button_height_ = (std::max)(button_height_, kMinBarButtonHeight);
        right_cursor_x_ = ImGui::GetWindowContentRegionMax().x;
    }
    return true;
}

void Navbar::End() {
    ImGui::EndMainMenuBar();
    if (pushed_frame_padding_) {
        ImGui::PopStyleVar();
        pushed_frame_padding_ = false;
    }
}

bool Navbar::BeginDropdown(const NavItem& item) {
    if (style_.layout == NavbarStyle::Layout::Menus) {
        return ImGui::BeginMenu(item.label);
    }

    PlaceItem(item, true);

    bool open_popup = item.open_requested;
    if (UseIcon(item)) {
        open_popup |= DrawIconButton(item, true);
    } else {
        open_popup |= DrawTextButton(item, true);
    }

    popup_id_ = std::string("##navbar_popup_") + item.id;
    if (open_popup) {
        ImGui::OpenPopup(popup_id_.c_str());
    }
    return ImGui::BeginPopup(popup_id_.c_str());
}

void Navbar::EndDropdown() {
    if (style_.layout == NavbarStyle::Layout::Menus) {
        ImGui::EndMenu();
    } else {
        ImGui::EndPopup();
    }
}

bool Navbar::Button(const NavItem& item) {
    if (style_.layout == NavbarStyle::Layout::Menus) {
        return ImGui::MenuItem(item.label);
    }

    PlaceItem(item, false);
    return UseIcon(item) ? DrawIconButton(item, false) : DrawTextButton(item, false);
}

bool Navbar::UseIcon(const NavItem& item) const {
    return style_.use_icons && item.icon != (ImTextureID)0;
}

float Navbar::IconSize() const {
    const float max_icon_size = button_height_ - style_.button_padding.y * 2.0f;
    return (std::max)((std::min)(requested_icon_size_, max_icon_size), kMinIconSize);
}

float Navbar::DropdownArrowSlotWidth(float icon_size) const {
    return (std::max)(icon_size * 0.375f, kMinArrowSlot);
}

float Navbar::ItemWidth(const NavItem& item, bool dropdown) const {
    if (UseIcon(item)) {
        const float icon_size = IconSize();
        return dropdown
            ? icon_size + dropdown_padding_.x * 2.0f + DropdownArrowSlotWidth(icon_size)
            : icon_size + style_.button_padding.x * 2.0f;
    }

    const ImVec2& padding = dropdown ? dropdown_padding_ : style_.button_padding;
    return ImGui::CalcTextSize(item.label).x + padding.x * 2.0f;
}

void Navbar::PlaceItem(const NavItem& item, bool dropdown) {
    if (!item.align_right) {
        return;
    }

    const float x = right_cursor_x_ - ItemWidth(item, dropdown) - ImGui::GetStyle().FramePadding.x;
    right_cursor_x_ = x;
    ImGui::SetCursorPosX(x);
}

void Navbar::DrawDropdownArrow() const {
    const ImVec2 item_min = ImGui::GetItemRectMin();
    const ImVec2 item_max = ImGui::GetItemRectMax();
    const float item_height = item_max.y - item_min.y;
    const float arrow_size = arrow_size_for_height(item_height);
    const float right_gutter = ImGui::GetStyle().FramePadding.x * 0.55f;
    const float arrow_cx = item_max.x - right_gutter - arrow_size;
    const float arrow_cy = item_min.y + item_height * 0.5f + 0.5f;
    ImGui::GetWindowDrawList()->AddTriangleFilled(
        ImVec2(arrow_cx - arrow_size, arrow_cy - arrow_size * 0.6f),
        ImVec2(arrow_cx + arrow_size, arrow_cy - arrow_size * 0.6f),
        ImVec2(arrow_cx, arrow_cy + arrow_size * 0.7f),
        ImGui::GetColorU32(ImGuiCol_Text));
}

bool Navbar::DrawIconButton(const NavItem& item, bool dropdown) {
    const ImVec2& padding = dropdown ? dropdown_padding_ : style_.button_padding;
    const float icon_size = IconSize();
    const float arrow_slot_width = dropdown ? DropdownArrowSlotWidth(icon_size) : 0.0f;
    const float button_width = icon_size + padding.x * 2.0f + arrow_slot_width;
    const std::string button_id = std::string("##") + item.id + "_icon";

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, padding);
    const bool clicked = ImGui::Button(button_id.c_str(), ImVec2(button_width, button_height_));

    const ImVec2 item_min = ImGui::GetItemRectMin();
    const ImVec2 item_max = ImGui::GetItemRectMax();
    const float item_height = item_max.y - item_min.y;

    float draw_icon_size = icon_size;
    float icon_x = 0.0f;
    const float max_icon_height = item_height - padding.y * 2.0f;
    if (dropdown) {
        const float icon_area_min_x = item_min.x + padding.x;
        const float icon_area_max_x = item_max.x - padding.x - arrow_slot_width;
        const float icon_area_width = icon_area_max_x - icon_area_min_x;
        draw_icon_size = (std::min)(draw_icon_size, icon_area_width);
        draw_icon_size = (std::max)((std::min)(draw_icon_size, max_icon_height), kMinDrawnIconSize);
        icon_x = icon_area_min_x;
        if (icon_area_max_x > icon_area_min_x && icon_area_width > draw_icon_size) {
            icon_x = icon_area_min_x + (icon_area_width - draw_icon_size) * 0.5f;
        }
    } else {
        draw_icon_size = (std::max)((std::min)(draw_icon_size, max_icon_height), kMinDrawnIconSize);
        icon_x = item_min.x + (button_width - draw_icon_size) * 0.5f;
    }
    const float icon_y = item_min.y + (item_height - draw_icon_size) * 0.5f;

    ImGui::GetWindowDrawList()->AddImage(
        item.icon,
        ImVec2(icon_x, icon_y),
        ImVec2(icon_x + draw_icon_size, icon_y + draw_icon_size),
        ImVec2(0.0f, 0.0f),
        ImVec2(1.0f, 1.0f),
        ImGui::GetColorU32(get_icon_tint()));

    if (dropdown) {
        DrawDropdownArrow();
    }
    ImGui::PopStyleVar();
    Tooltip(item);
    return clicked;
}

bool Navbar::DrawTextButton(const NavItem& item, bool dropdown) {
    const std::string button_label = std::string(item.label) + "##" + item.id;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, dropdown ? dropdown_padding_ : style_.button_padding);
    const bool clicked = ImGui::Button(button_label.c_str(), ImVec2(0.0f, button_height_));
    if (dropdown) {
        DrawDropdownArrow();
    }
    ImGui::PopStyleVar();
    Tooltip(item);
    return clicked;
}

void Navbar::Tooltip(const NavItem& item) const {
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", tooltip_text(item));
    }
}

} // namespace imcore
