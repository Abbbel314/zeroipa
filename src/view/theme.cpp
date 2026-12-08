/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "theme.h"

#include "ui_const.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace view {
namespace {

MachineTheme g_machine_theme;

std::string trim(std::string value) {
    const auto is_not_space = [](unsigned char character) {
        return !std::isspace(character);
    };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), is_not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), is_not_space).base(), value.end());
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

/* 只认 rrggbb / #rrggbb，别的当没写 —— 坏值不该把整个界面配色搞崩。 */
bool parse_hex(const std::string& text, uint32_t& result) {
    auto digits = trim(text);
    if (!digits.empty() && digits.front() == '#') {
        digits.erase(0, 1);
    }
    if (digits.size() != 6) {
        return false;
    }
    for (const char character : digits) {
        if (!std::isxdigit(static_cast<unsigned char>(character))) {
            return false;
        }
    }
    result = static_cast<uint32_t>(std::stoul(digits, nullptr, 16));
    return true;
}

/* appearance 优先级：文件里的 dark/light → 环境变量 CPZ_APPEARANCE → 深色。
 * 设备系统没有深浅开关，auto 只能落到深色兜底。 */
bool decide_dark_mode(const std::string& appearance, bool has_appearance) {
    std::string want = has_appearance ? lowercase(trim(appearance)) : std::string();
    if (want != "dark" && want != "light") {
        const char* env = std::getenv("CPZ_APPEARANCE");
        want = env ? lowercase(trim(env)) : std::string();
    }
    return want != "light";
}

inline lv_color_t pick(uint32_t override_color, uint32_t fallback) {
    return lv_color_hex(override_color ? override_color : fallback);
}

} // namespace

MachineTheme load_machine_theme() {
    MachineTheme theme;

    std::vector<std::string> candidates;
    if (const char* env_path = std::getenv("CPZ_THEME"); env_path && *env_path) {
        candidates.emplace_back(env_path);
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        candidates.emplace_back(std::string(home) + "/.config/cpz/theme.conf");
    }
    candidates.emplace_back("/etc/cpz/theme.conf");

    std::string appearance;
    bool has_appearance = false;

    for (const auto& path : candidates) {
        std::ifstream input(path);
        if (!input) {
            continue;
        }

        theme.loaded = true;
        theme.source = path;

        std::string section;
        std::string line;
        while (std::getline(input, line)) {
            // 行首 # / ; 才是注释：颜色值本身就带 #
            line = trim(line);
            if (line.empty() || line.front() == '#' || line.front() == ';') {
                continue;
            }
            if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
                section = lowercase(trim(line.substr(1, line.size() - 2)));
                continue;
            }
            const auto separator = line.find('=');
            if (separator == std::string::npos || section != "theme") {
                continue;
            }

            const auto key = lowercase(trim(line.substr(0, separator)));
            auto value = trim(line.substr(separator + 1));
            if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') &&
                value.back() == value.front()) {
                value = trim(value.substr(1, value.size() - 2));
            }

            if (key == "appearance") {
                appearance = value;
                has_appearance = true;
                continue;
            }

            uint32_t color = 0;
            if (!parse_hex(value, color)) {
                continue;
            }
            if (key == "accent") {
                theme.accent = color;
            } else if (key == "body") {
                theme.body = color;
            } else if (key == "card") {
                theme.card = color;
            } else if (key == "action" || key == "bar") {
                theme.bar = color;
            } else if (key == "button") {
                theme.button = color;
            } else if (key == "border") {
                theme.border = color;
            } else if (key == "text") {
                theme.text = color;
            } else if (key == "disabled" || key == "text_disabled") {
                theme.text_disabled = color;
            } else if (key == "primary") {
                theme.primary = color;
            } else if (key == "info") {
                theme.info = color;
            } else if (key == "success") {
                theme.success = color;
            } else if (key == "warning") {
                theme.warning = color;
            } else if (key == "error") {
                theme.error = color;
            }
        }
        break; // 找到第一份就停，后面的不再看
    }

    theme.has_appearance = has_appearance;
    theme.dark_mode = decide_dark_mode(appearance, has_appearance);
    if (theme.primary == 0 && theme.accent != 0) {
        theme.primary = theme.accent; // 只给 accent 时主色跟着走；显式 primary 优先
    }
    return theme;
}

void set_machine_theme(const MachineTheme& theme) {
    g_machine_theme = theme;
}

const MachineTheme& machine_theme() {
    return g_machine_theme;
}

ThemePalette palette(bool dark_mode) {
    const auto& machine = machine_theme();

    if (dark_mode) {
        return {
            pick(machine.body, color::dark::kBody),
            pick(machine.card, color::dark::kCard),
            pick(machine.bar, color::dark::kAction),
            pick(machine.button, color::dark::kButton),
            pick(machine.border, color::dark::kBorder),
            pick(machine.text, color::dark::kTextPrimary),
            pick(machine.text_disabled, color::dark::kTextDisabled),
            pick(machine.primary, color::dark::kPrimary),
            pick(machine.info, color::dark::kInfo),
            pick(machine.success, color::dark::kSuccess),
            pick(machine.warning, color::dark::kWarning),
            pick(machine.error, color::dark::kError),
        };
    }

    return {
        pick(machine.body, color::light::kBody),
        pick(machine.card, color::light::kCard),
        pick(machine.bar, color::light::kAction),
        pick(machine.button, color::light::kButton),
        pick(machine.border, color::light::kBorder),
        pick(machine.text, color::light::kTextPrimary),
        pick(machine.text_disabled, color::light::kTextDisabled),
        pick(machine.primary, color::light::kPrimary),
        pick(machine.info, color::light::kInfo),
        pick(machine.success, color::light::kSuccess),
        pick(machine.warning, color::light::kWarning),
        pick(machine.error, color::light::kError),
    };
}

void apply_lvgl_theme(lv_display_t* display, bool dark_mode, const lv_font_t* font) {
    if (!display) {
        return;
    }

    const auto colors = palette(dark_mode);
    lv_theme_t* theme = lv_theme_default_init(display, colors.primary, colors.info, dark_mode, font);
    lv_display_set_theme(display, theme);
}

} // namespace view
