/*
 * ZeroIPA - IPA list screen
 * SPDX-License-Identifier: MIT
 */

#include "butter_screen.h"

#include "asset_manager.h"
#include "backend_bridge.h"
#include "bindings.h"
#include "theme.h"

#include <algorithm>

namespace screen {

ButterScreen* ButterScreen::active_ = nullptr;

ButterScreen::ButterScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    active_ = this;
    init();
}

ButterScreen::~ButterScreen() {
    if (active_ == this) {
        active_ = nullptr;
    }
}

void ButterScreen::build_content(lv_obj_t* content) {
    auto* root = lv_obj_create(content);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(root, 2, 0);
    lv_obj_set_style_pad_row(root, 0, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    auto* font12 = assets().load_standard_font(12, app::StandardFontWeight::Regular);
    auto* font13 = assets().load_standard_font(13, app::StandardFontWeight::Regular);

    const auto result = backend::list_ipas();
    for (size_t i = 1; i < result.lines.size(); ++i) {
        rows_.push_back(result.lines[i]);
    }

    auto* title = lv_label_create(root);
    lv_label_set_text(title, result.lines.empty() ? "IPA 文件" : result.lines.front().c_str());
    lv_obj_set_style_text_font(title, font12 ? font12 : &lv_font_montserrat_12, 0);
    reactive::bind_theme(title, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    row_labels_.reserve(kVisibleRows);
    for (int i = 0; i < kVisibleRows; ++i) {
        auto* label = lv_label_create(root);
        lv_obj_set_width(label, 300);
        lv_obj_set_style_text_font(label, font13 ? font13 : &lv_font_montserrat_14, 0);
        lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
        row_labels_.push_back(label);
    }

    footer_ = lv_label_create(root);
    lv_label_set_text(footer_, "F/X 上下 Z/C 左右 ENT 选 DEL 返回");
    lv_obj_set_style_text_font(footer_, font12 ? font12 : &lv_font_montserrat_12, 0);
    reactive::bind_theme(footer_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    refresh();
}

void ButterScreen::refresh() {
    const auto colors = view::palette(view_model().is_dark_mode());
    const int count = static_cast<int>(rows_.size());
    cursor_ = std::clamp(cursor_, 0, std::max(0, count - 1));
    top_ = std::clamp(top_, 0, std::max(0, count - kVisibleRows));
    if (cursor_ < top_) {
        top_ = cursor_;
    } else if (cursor_ >= top_ + kVisibleRows) {
        top_ = cursor_ - kVisibleRows + 1;
    }

    for (int i = 0; i < kVisibleRows; ++i) {
        auto* label = row_labels_[i];
        const int idx = top_ + i;
        if (idx >= count) {
            lv_label_set_text(label, "");
            continue;
        }
        const bool selected = idx == cursor_;
        const std::string text = std::string(selected ? "> " : "  ") + rows_[idx];
        lv_label_set_text(label, text.c_str());
        lv_obj_set_style_text_color(label, selected ? colors.primary : colors.text, 0);
    }
}

void ButterScreen::move(int delta) {
    if (rows_.empty()) {
        return;
    }
    cursor_ = std::clamp(cursor_ + delta, 0, static_cast<int>(rows_.size()) - 1);
    refresh();
}

void ButterScreen::confirm() {
    if (rows_.empty()) {
        return;
    }
    const auto result = backend::select_ipa(cursor_ + 1);
    if (footer_ && !result.lines.empty()) {
        lv_label_set_text(footer_, result.lines.front().c_str());
    }
}

bool ButterScreen::handle_active_key(uint32_t key) {
    if (!active_) {
        return false;
    }
    switch (key) {
        case LV_KEY_UP:
        case LV_KEY_LEFT:
        case 'f':
        case 'F':
        case 'z':
        case 'Z':
            active_->move(-1);
            return true;
        case LV_KEY_DOWN:
        case LV_KEY_RIGHT:
        case 'x':
        case 'X':
        case 'c':
        case 'C':
            active_->move(1);
            return true;
        case LV_KEY_ENTER:
            active_->confirm();
            return true;
        default:
            return false;
    }
}

} // namespace screen
