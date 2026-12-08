/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lvgl.h"

#include <cstdint>
#include <string>

namespace view {

constexpr int kScreenWidth    = 320;
constexpr int kScreenHeight   = 170;
constexpr int kTitleBarHeight = 30;
constexpr int kNavBarHeight   = 30;

struct ThemePalette {
    lv_color_t background;
    lv_color_t surface;
    lv_color_t bar;
    lv_color_t button;
    lv_color_t border;
    lv_color_t text;
    lv_color_t text_disabled;
    lv_color_t primary;
    lv_color_t info;
    lv_color_t success;
    lv_color_t warning;
    lv_color_t error;
};

/* 机器主题：设备上所有 Zero* 应用共用一份，改一处全部跟随。
 * 查找顺序：环境变量 CPZ_THEME → $HOME/.config/cpz/theme.conf → /etc/cpz/theme.conf
 * 文件格式（INI，与 Python 应用里的解析规则逐条对齐）：
 *     [theme]
 *     appearance = dark        ; dark / light / auto
 *     accent     = #63e2b7     ; 主色
 *     primary    =             ; 也能逐项覆盖 token，留空/缺省=不覆盖
 * 颜色字段用 0 表示「未设置」，因此纯黑 #000000 不能当覆盖色用。
 */
struct MachineTheme {
    bool loaded = false;         // 找到并读到了配置文件
    bool has_appearance = false; // 文件里显式写了 appearance
    bool dark_mode = true;       // 最终判定结果
    std::string source;

    uint32_t accent = 0;
    uint32_t body = 0;
    uint32_t card = 0;
    uint32_t bar = 0;
    uint32_t button = 0;
    uint32_t border = 0;
    uint32_t text = 0;
    uint32_t text_disabled = 0;
    uint32_t primary = 0;
    uint32_t info = 0;
    uint32_t success = 0;
    uint32_t warning = 0;
    uint32_t error = 0;
};

ThemePalette palette(bool dark_mode);
void apply_lvgl_theme(lv_display_t* display, bool dark_mode, const lv_font_t* font = LV_FONT_DEFAULT);

// 读文件得到机器主题（不改全局状态）
MachineTheme load_machine_theme();
// 生效：palette() 从这里取 accent 与覆盖色
void set_machine_theme(const MachineTheme& theme);
const MachineTheme& machine_theme();

} // namespace view
