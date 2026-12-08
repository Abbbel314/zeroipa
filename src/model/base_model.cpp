/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_model.h"

namespace model {

const char* BaseModel::app_title() const {
    return "ZeroiOSSideload";
}

const char* BaseModel::greeting() const {
    return "Sideload station ready";
}

bool BaseModel::dark_mode() const {
    return dark_mode_;
}

void BaseModel::set_dark_mode(bool enabled) {
    dark_mode_ = enabled;
}

void BaseModel::toggle_dark_mode() {
    dark_mode_ = !dark_mode_;
}

AppPage BaseModel::current_page() const {
    return current_page_;
}


void BaseModel::set_current_page(AppPage page) {
    current_page_ = page;
}

void BaseModel::toggle_page() {
    switch (current_page_) {
        case AppPage::Home:    current_page_ = AppPage::IpaList; break;
        case AppPage::IpaList: current_page_ = AppPage::Sign;    break;
        case AppPage::Sign:    current_page_ = AppPage::Status;  break;
        case AppPage::Status:  current_page_ = AppPage::Home;    break;
    }
}

} // namespace model
