/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace app {

struct ApplicationConfig {
    bool dark_mode = false;
    // 配置文件里显式写了 dark_mode 才为 true；没写就跟随机器主题
    bool has_dark_mode = false;
    // 外观三态：auto（跟随机器）/ dark / light，优先级高于 dark_mode
    std::string appearance = "auto";
    bool has_appearance = false;
};

bool load_application_config(const std::string& path,
                             ApplicationConfig& config,
                             std::string& error);
bool save_application_config(const std::string& path,
                             const ApplicationConfig& config,
                             std::string& error);
// 只把 appearance 这一个键写回文件，其它行原样保留（界面切外观用）
bool save_application_appearance(const std::string& path,
                                 const std::string& appearance,
                                 std::string& error);

} // namespace app
