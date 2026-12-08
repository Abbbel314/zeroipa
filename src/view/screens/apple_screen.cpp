/*
 * ZeroiOSSideload - Home screen
 * SPDX-License-Identifier: MIT
 */

#include "apple_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

#include <cstddef>

namespace screen {
namespace {

struct HomeTile {
    const char* icon;
    const char* label;
};

constexpr HomeTile kTiles[] = {
    {"\uE2D6", "IPA"},          // key -> IPA
    {"\uE40C", "Sign"},         // shield-check -> sign config
    {"\uE2C8", "Status"},       // contacts -> status
    {"\uE2CE", "Help"},         // info -> tutorial
};

constexpr size_t kTileCount = sizeof(kTiles) / sizeof(kTiles[0]);
constexpr int32_t kCardHeight = 78;
constexpr int32_t kIconGap = 8;

void icon_theme_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* icon = lv_observer_get_target_obj(observer);
    if (!icon) {
        return;
    }
    const auto colors = view::palette(lv_subject_get_int(subject) != 0);
    lv_obj_set_style_text_color(icon, colors.primary, 0);
}

} // namespace

AppleScreen::AppleScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void AppleScreen::build_content(lv_obj_t* content) {
    auto* root = lv_obj_create(content);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(root, 6, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    auto* icon_font = assets().load_font("Phosphor-Fill.ttf", 26);
    auto* label_font = assets().load_standard_font(12);
    const auto colors = view::palette(view_model().is_dark_mode());

    for (size_t i = 0; i < kTileCount; ++i) {
        const auto& tile = kTiles[i];

        auto* card = lv_obj_create(root);
        lv_obj_remove_style_all(card);
        /* Percentage width keeps four tiles inside the 320px LCD and any narrower screen. */
        lv_obj_set_width(card, LV_PCT(23));
        lv_obj_set_height(card, kCardHeight);
        lv_obj_set_style_radius(card, 6, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_pad_all(card, 4, 0);
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(card, kIconGap, 0);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
        reactive::bind_theme(card, view_model().dark_mode_subject(), reactive::ThemeRole::Button);

        auto* icon = lv_label_create(card);
        lv_label_set_text(icon, tile.icon);
        if (icon_font) {
            lv_obj_set_style_text_font(icon, icon_font, 0);
        }
        lv_obj_set_style_text_color(icon, colors.primary, 0);
        lv_subject_add_observer_obj(view_model().dark_mode_subject(),
                                    icon_theme_observer,
                                    icon,
                                    nullptr);

        auto* label = lv_label_create(card);
        lv_label_set_text(label, tile.label);
        if (label_font) {
            lv_obj_set_style_text_font(label, label_font, 0);
        }
        lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        reactive::bind_theme(label, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    }
}

} // namespace screen
