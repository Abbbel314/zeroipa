/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <cstdint>
#include <string>
#include <vector>

namespace screen {

class ButterScreen : public BaseScreen {
public:
    ButterScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);
    ~ButterScreen() override;

    // Forward keys from the global shortcut controller while this page is shown.
    static bool handle_active_key(uint32_t key);

private:
    void build_content(lv_obj_t* content) override;
    void move(int delta);
    void confirm();
    void refresh();

    static ButterScreen* active_;

    std::vector<std::string> rows_;
    std::vector<lv_obj_t*> row_labels_;
    lv_obj_t* footer_{nullptr};
    int cursor_{0};
    int top_{0};
    static constexpr int kVisibleRows = 4;
};

} // namespace screen
