/*
 * ZeroIPA - Sign configuration screen
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <string>

namespace screen {

class SignScreen : public BaseScreen {
public:
    SignScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);
    ~SignScreen() override;

private:
    void build_content(lv_obj_t* content) override;

    void build_progress(lv_obj_t* parent);
    void apply_progress_theme(bool dark_mode);
    void update_progress();

    static void poll_timer_cb(lv_timer_t* timer);
    static void progress_theme_observer(lv_observer_t* observer, lv_subject_t* subject);

    lv_timer_t* poll_timer_{nullptr};
    lv_obj_t* progress_panel_{nullptr};
    lv_obj_t* progress_label_{nullptr};
    lv_obj_t* progress_track_{nullptr};
    lv_obj_t* progress_indicator_{nullptr};
    lv_obj_t* hint_label_{nullptr};
    std::string hint_text_;
    bool progress_visible_{false};
    float phase_{0.0f};
};

} // namespace screen
