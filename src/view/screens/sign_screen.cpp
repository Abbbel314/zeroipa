/*
 * ZeroIPA - Sign configuration screen
 * SPDX-License-Identifier: MIT
 */

#include "sign_screen.h"

#include "asset_manager.h"
#include "backend_bridge.h"
#include "bindings.h"
#include "theme.h"

#include <cmath>
#include <cstdint>

namespace screen {
namespace {

constexpr int32_t kPanelW = 236;
constexpr int32_t kPanelH = 58;
constexpr int32_t kTrackW = 212;
constexpr int32_t kTrackH = 9;
constexpr int32_t kIndicatorW = 64;
constexpr uint32_t kPollPeriodMs = 30;
// One ping-pong round trip per second: 30ms steps of a 1.0s phase.
constexpr float kPhaseStep = static_cast<float>(kPollPeriodMs) / 1000.0f;

} // namespace

SignScreen::SignScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

SignScreen::~SignScreen() {
    if (poll_timer_) {
        lv_timer_delete(poll_timer_);
        poll_timer_ = nullptr;
    }
}

void SignScreen::build_content(lv_obj_t* content) {
    auto* root = lv_obj_create(content);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(root, 2, 0);
    lv_obj_set_style_pad_row(root, 0, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    auto* font12 = assets().load_standard_font(12, app::StandardFontWeight::Regular);

    const auto result = backend::config();
    for (const auto& row : result.lines) {
        auto* label = lv_label_create(root);
        lv_label_set_text(label, row.c_str());
        lv_obj_set_style_text_font(label, font12 ? font12 : &lv_font_montserrat_12, 0);
        reactive::bind_theme(label, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    }

    hint_text_ = result.ok ? "ENT 签名  |  DEL 返回"
                           : "无配置  |  见 ~/.config/zeroipa";
    hint_label_ = lv_label_create(root);
    lv_label_set_text(hint_label_, hint_text_.c_str());
    lv_obj_set_style_text_font(hint_label_, font12 ? font12 : &lv_font_montserrat_12, 0);
    reactive::bind_theme(hint_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    build_progress(content);

    poll_timer_ = lv_timer_create(poll_timer_cb, kPollPeriodMs, this);
}

void SignScreen::build_progress(lv_obj_t* parent) {
    progress_panel_ = lv_obj_create(parent);
    lv_obj_remove_style_all(progress_panel_);
    lv_obj_set_size(progress_panel_, kPanelW, kPanelH);
    lv_obj_align(progress_panel_, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_radius(progress_panel_, 10, 0);
    lv_obj_set_style_border_width(progress_panel_, 1, 0);
    lv_obj_clear_flag(progress_panel_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(progress_panel_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(progress_panel_, LV_OBJ_FLAG_HIDDEN);

    auto* font12 = assets().load_standard_font(12, app::StandardFontWeight::Regular);

    progress_label_ = lv_label_create(progress_panel_);
    lv_label_set_text(progress_label_, "签名中…");
    lv_obj_set_style_text_font(progress_label_, font12 ? font12 : &lv_font_montserrat_12, 0);
    lv_obj_align(progress_label_, LV_ALIGN_TOP_MID, 0, 8);

    progress_track_ = lv_obj_create(progress_panel_);
    lv_obj_remove_style_all(progress_track_);
    lv_obj_set_size(progress_track_, kTrackW, kTrackH);
    lv_obj_set_style_radius(progress_track_, 4, 0);
    lv_obj_align(progress_track_, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_clear_flag(progress_track_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(progress_track_, LV_OBJ_FLAG_CLICKABLE);

    progress_indicator_ = lv_obj_create(progress_track_);
    lv_obj_remove_style_all(progress_indicator_);
    lv_obj_set_size(progress_indicator_, kIndicatorW, kTrackH);
    lv_obj_set_style_radius(progress_indicator_, 4, 0);
    lv_obj_set_pos(progress_indicator_, 0, 0);
    lv_obj_clear_flag(progress_indicator_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(progress_indicator_, LV_OBJ_FLAG_CLICKABLE);

    lv_subject_add_observer_obj(view_model().dark_mode_subject(),
                                progress_theme_observer,
                                progress_panel_,
                                this);
}

void SignScreen::apply_progress_theme(bool dark_mode) {
    const auto colors = view::palette(dark_mode);
    if (progress_panel_) {
        lv_obj_set_style_bg_opa(progress_panel_, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(progress_panel_, colors.surface, 0);
        lv_obj_set_style_border_color(progress_panel_, colors.border, 0);
    }
    if (progress_label_) {
        lv_obj_set_style_text_color(progress_label_, colors.text, 0);
    }
    if (progress_track_) {
        lv_obj_set_style_bg_opa(progress_track_, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(progress_track_, colors.button, 0);
    }
    if (progress_indicator_) {
        lv_obj_set_style_bg_opa(progress_indicator_, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(progress_indicator_, colors.primary, 0);
    }
}

void SignScreen::progress_theme_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* self = static_cast<SignScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->apply_progress_theme(lv_subject_get_int(subject) != 0);
    }
}

void SignScreen::poll_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<SignScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->update_progress();
    }
}

void SignScreen::update_progress() {
    const bool running = backend::sign_async_running();
    if (running) {
        if (!progress_visible_) {
            progress_visible_ = true;
            phase_ = 0.0f;
            if (progress_panel_) {
                lv_obj_remove_flag(progress_panel_, LV_OBJ_FLAG_HIDDEN);
            }
            if (hint_label_) {
                lv_obj_add_flag(hint_label_, LV_OBJ_FLAG_HIDDEN);
            }
        }
        phase_ += kPhaseStep;
        if (phase_ >= 1.0f) {
            phase_ -= 1.0f;
        }
        // Ping-pong 0..1..0 over one second, ease in/out via cosine.
        const float t = 0.5f - 0.5f * std::cos(6.2831853f * phase_);
        if (progress_indicator_) {
            constexpr int32_t kTravel = kTrackW - kIndicatorW;
            lv_obj_set_x(progress_indicator_, static_cast<int32_t>(t * kTravel));
        }
    }
    else if (progress_visible_) {
        progress_visible_ = false;
        if (progress_panel_) {
            lv_obj_add_flag(progress_panel_, LV_OBJ_FLAG_HIDDEN);
        }
        if (hint_label_) {
            lv_label_set_text(hint_label_, hint_text_.c_str());
            lv_obj_remove_flag(hint_label_, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

} // namespace screen
