/*
 * ZeroiOSSideload - IPA list screen
 * SPDX-License-Identifier: MIT
 */

#include "butter_screen.h"

#include "asset_manager.h"
#include "backend_bridge.h"
#include "bindings.h"

namespace screen {

ButterScreen::ButterScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void ButterScreen::build_content(lv_obj_t* content) {
    auto* root = lv_obj_create(content);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(root, 5, 0);
    lv_obj_set_style_pad_row(root, 3, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    auto* font12 = assets().load_standard_font(12, app::StandardFontWeight::Regular);
    auto* font13 = assets().load_standard_font(13, app::StandardFontWeight::Regular);

    const auto result = backend::list_ipas();

    auto* title = lv_label_create(root);
    lv_label_set_text(title, result.lines.empty() ? "IPA files" : result.lines.front().c_str());
    lv_obj_set_style_text_font(title, font12 ? font12 : &lv_font_montserrat_12, 0);
    reactive::bind_theme(title, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    for (size_t i = 1; i < result.lines.size(); ++i) {
        auto* label = lv_label_create(root);
        lv_label_set_text(label, result.lines[i].c_str());
        lv_obj_set_style_text_font(label, font13 ? font13 : &lv_font_montserrat_14, 0);
        reactive::bind_theme(label, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    }

    auto* footer = lv_label_create(root);
    lv_label_set_text(footer, "DEL back  |  put .ipa in ~/ipa");
    lv_obj_set_style_text_font(footer, font12 ? font12 : &lv_font_montserrat_12, 0);
    reactive::bind_theme(footer, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

} // namespace screen
