/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include "application_config.h"
#include "asset_manager.h"
#include "backend_bridge.h"
#include "help_popup.h"
#include "butter_screen.h"
#include "logger.h"
#include "linux_input.h"
#include "screenshot_service.h"
#include "screen_manager.h"
#include "base_viewmodel.h"
#include "theme.h"
#include "toast.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>

#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#endif

#if !USE_DESKTOP
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif

#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif

#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif

#ifndef APP_CONFIG_FILE
#define APP_CONFIG_FILE "template-app.conf"
#endif

namespace app {
namespace {

void quit_requested_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* running = static_cast<bool*>(lv_observer_get_user_data(observer));
    if (running && lv_subject_get_int(subject)) {
        *running = false;
    }
}

void help_requested_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* popup = static_cast<view::widgets::HelpPopup*>(lv_observer_get_user_data(observer));
    if (!popup || !lv_subject_get_int(subject)) {
        return;
    }
    if (popup->visible()) {
        popup->hide();
    }
    else {
        // The page is available through the popup's own show() at click time;
        // use Home as the neutral context for a nav-bar triggered help.
        popup->show(model::AppPage::Home);
    }
}

std::string writable_config_path() {
#if USE_DESKTOP
    return APP_CONFIG_FILE;
#else
    if (const char* xdg_config_home = std::getenv("XDG_CONFIG_HOME")) {
        const std::filesystem::path root(xdg_config_home);
        if (!root.empty() && root.is_absolute()) {
            return (root / "zeroipa" / "zeroipa.conf").string();
        }
    }
    if (const char* home = std::getenv("HOME")) {
        const std::filesystem::path root(home);
        if (!root.empty() && root.is_absolute()) {
            return (root / ".config" / "zeroipa" / "zeroipa.conf").string();
        }
    }
    return APP_CONFIG_FILE;
#endif
}

// 外观切换的上下文：ShortcutController 通过无状态的函数指针 + user_data 调进来，
// 这里拿着当前三态、要重绘的对象和配置落点。
struct ThemeToggleContext {
    std::string appearance;          // auto / dark / light
    viewmodel::BaseViewModel* view_model;
    lv_display_t* display;
    const lv_font_t* font;
    const std::string* config_path;
};

const char* toggle_theme_callback(void* user_data) {
    auto* ctx = static_cast<ThemeToggleContext*>(user_data);
    if (!ctx) {
        return "";
    }

    static const char* const kCycle[] = {"auto", "dark", "light"};
    int index = 0;
    for (int i = 0; i < 3; ++i) {
        if (ctx->appearance == kCycle[i]) {
            index = i;
            break;
        }
    }
    ctx->appearance = kCycle[(index + 1) % 3];

    const bool dark = ctx->appearance == "auto" ? view::machine_theme().dark_mode
                                                : (ctx->appearance == "dark");
    ctx->view_model->set_dark_mode(dark);
    view::apply_lvgl_theme(ctx->display, dark, ctx->font);

    std::string error;
    if (save_application_appearance(*ctx->config_path, ctx->appearance, error)) {
        LOG_INFO("appearance={} saved to {}", ctx->appearance, *ctx->config_path);
    } else {
        LOG_WARN("failed to save appearance to {}: {}", *ctx->config_path, error);
    }

    if (ctx->appearance == "auto") {
        return "跟随机器";
    }
    return ctx->appearance == "dark" ? "深色" : "浅色";
}

class ShortcutController {
public:
    using ThemeToggleHandler = const char* (*)(void* user_data);

    ShortcutController(viewmodel::BaseViewModel& view_model, AssetManager& assets,
                       ThemeToggleHandler toggle_theme = nullptr, void* toggle_theme_data = nullptr)
        : view_model_(view_model),
          toggle_theme_(toggle_theme),
          toggle_theme_data_(toggle_theme_data),
          toast_(std::make_unique<view::widgets::Toast>(lv_layer_top(), view_model, assets)),
          help_popup_(std::make_unique<view::widgets::HelpPopup>(lv_layer_top(), view_model, assets)) {
        toast_->build();
        help_popup_->build();
        help_observer_ = lv_subject_add_observer(view_model.help_requested_subject(),
                                                 help_requested_observer,
                                                 help_popup_.get());
        platform::set_global_key_listener(global_key_listener, this);
        platform::set_key_release_listener(key_release_listener, this);
        platform::set_hold_progress_listener(hold_progress_listener, this);
        build_hold_banner(assets);
    }

    ~ShortcutController() {
        if (help_observer_) {
            lv_observer_remove(help_observer_);
        }
        platform::clear_hold_progress_listener(hold_progress_listener, this);
        platform::clear_key_release_listener(key_release_listener, this);
        platform::clear_global_key_listener(global_key_listener, this);
        if (hold_banner_) {
            lv_obj_delete(hold_banner_);
            hold_banner_ = nullptr;
        }
    }

    // Called from the main loop; surfaces the async sign result as a toast.
    void poll_sign() {
        backend::CommandResult result;
        if (!backend::sign_async_take_result(result)) {
            return;
        }
        if (result.ok) {
            const std::string first = result.lines.empty() ? "signed" : result.lines.front();
            LOG_INFO("sign finished: ok ({})", first);
            toast_->show(first, view::widgets::ToastTone::Success, 2600);
        }
        else {
            const std::string err = result.lines.empty() ? "sign failed" : result.lines.front();
            LOG_WARN("sign finished: failed ({})", err);
            toast_->show(err, view::widgets::ToastTone::Error, 3200);
        }
    }

private:
    bool handle_key(uint32_t key, bool long_pressed) {
        // Theme: key 9 (single press, fastest) or F12 (fn+P). Key 8 stays unbound.
        if (key == platform::kKeyTheme || key == '9') {
            if (!long_pressed && toggle_theme_ && toggle_theme_data_) {
                toast_->hide();
                const char* label = toggle_theme_(toggle_theme_data_);
                toast_->show(std::string("外观：") + (label ? label : ""),
                             view::widgets::ToastTone::Default,
                             2200);
            }
            return true;
        }

        if (key == platform::kKeyPrintScreen) {
            if (!long_pressed) {
                const auto result = platform::screenshot::capture_active_screen();
                if (result.success) {
                    LOG_INFO("screenshot saved: {}", result.path);
                    toast_->show_highlighted("已保存：",
                                             result.path,
                                             "",
                                             view::widgets::ToastTone::Success,
                                             5200,
                                             true);
                }
                else {
                    LOG_WARN("screenshot failed: {}", result.error);
                    toast_->show("截图失败：" + result.error,
                                 view::widgets::ToastTone::Error,
                                 3200);
                }
            }
            return true;
        }

        // While signing runs in the background, ignore ENTER repeats, page
        // switching and back/exit so the job isn't disturbed; the progress bar
        // on the Sign page reports state.
        if (backend::sign_async_running()) {
            return true;
        }

        // Key 7 opens the tutorial; while open, 7 switches CN/EN.
        if (key == '7') {
            if (!long_pressed) {
                if (help_popup_->visible()) {
                    help_popup_->toggle_language();
                }
                else {
                    toast_->hide();
                    help_popup_->show(view_model_.current_page());
                }
            }
            return true;
        }

        if (help_popup_->visible()) {
            if ((key == LV_KEY_ESC || key == LV_KEY_DEL || key == LV_KEY_BACKSPACE || key == ' ') &&
                !long_pressed) {
                help_popup_->hide();
            }
            return true;
        }

        // Number keys 4/5/6 jump to IPA/Sign/Status; key 8 stays unbound.
        if (!long_pressed) {
            switch (key) {
                case '4': view_model_.show_ipa_list_page(); return true;
                case '5': view_model_.show_sign_page();     return true;
                case '6': view_model_.show_status_page();   return true;
                default: break;
            }
        }

        // IPA list page: Z/C or arrows move the cursor, ENTER selects the IPA.
        if (!long_pressed && view_model_.current_page() == model::AppPage::IpaList &&
            screen::ButterScreen::handle_active_key(key)) {
            return true;
        }

        // ENTER on the Sign page starts signing on a background thread; the
        // result is polled in the main loop and shown as a toast.
        if (key == LV_KEY_ENTER && !long_pressed &&
            view_model_.current_page() == model::AppPage::Sign) {
            if (backend::sign_async_start()) {
                LOG_INFO("sign started (async)");
            }
            return true;
        }

        // DEL / BACKSPACE / SPACE all act as "back" (space is easy to hit on the small keypad).
        const bool is_back_key = key == LV_KEY_DEL || key == LV_KEY_BACKSPACE || key == ' ';
        if (is_back_key && !long_pressed) {
            if (view_model_.current_page() != model::AppPage::Home) {
                toast_->hide();
                view_model_.show_home_page();
            }
            return true;
        }

        const bool is_escape = key == LV_KEY_ESC;
        if (!is_escape) {
            return false;
        }

        // 对齐 ZeroFilmz：任何页面长按 ESC 2 秒直接退出，按住时显示倒计时
        if (long_pressed) {
            hide_hold_banner();
            toast_->hide();
            view_model_.request_quit();
        }
        else if (view_model_.current_page() != model::AppPage::Home) {
            view_model_.show_home_page();
        }
        else {
            toast_->show_highlighted("长按 ", "ESC", " 退出",
                                     view::widgets::ToastTone::Warning, 1600);
        }
        return true;
    }

    void handle_release(uint32_t key) {
        if (key == LV_KEY_ESC) {
            hide_hold_banner();
        }
    }

    // 顶部居中胶囊 + 进度条，与 ZeroFilmz 的 hold_banner 同款
    void build_hold_banner(AssetManager& assets) {
        constexpr int32_t kBannerW = 200;
        constexpr int32_t kBannerH = 28;
        constexpr int32_t kTrackW = 176;

        hold_banner_ = lv_obj_create(lv_layer_top());
        lv_obj_remove_style_all(hold_banner_);
        lv_obj_set_size(hold_banner_, kBannerW, kBannerH);
        lv_obj_align(hold_banner_, LV_ALIGN_TOP_MID, 0, 34);   // BODY_Y + 4
        lv_obj_set_style_radius(hold_banner_, 10, 0);
        lv_obj_set_style_border_width(hold_banner_, 1, 0);
        lv_obj_clear_flag(hold_banner_, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(hold_banner_, LV_OBJ_FLAG_CLICKABLE);

        hold_label_ = lv_label_create(hold_banner_);
        lv_obj_set_style_text_align(hold_label_, LV_TEXT_ALIGN_CENTER, 0);
        hold_font_ = assets.load_standard_font(11);
        if (hold_font_) {
            lv_obj_set_style_text_font(hold_label_, hold_font_, 0);
        }
        lv_obj_align(hold_label_, LV_ALIGN_TOP_MID, 0, 4);

        hold_track_ = lv_obj_create(hold_banner_);
        lv_obj_remove_style_all(hold_track_);
        lv_obj_set_size(hold_track_, kTrackW, 3);
        lv_obj_align(hold_track_, LV_ALIGN_BOTTOM_MID, 0, -4);
        lv_obj_set_style_radius(hold_track_, 1, 0);
        lv_obj_clear_flag(hold_track_, LV_OBJ_FLAG_SCROLLABLE);

        hold_fill_ = lv_obj_create(hold_track_);
        lv_obj_remove_style_all(hold_fill_);
        lv_obj_set_size(hold_fill_, 0, 3);
        lv_obj_set_style_radius(hold_fill_, 1, 0);
        lv_obj_clear_flag(hold_fill_, LV_OBJ_FLAG_SCROLLABLE);
        hide_hold_banner();
    }

    void hide_hold_banner() {
        if (hold_banner_) {
            lv_obj_add_flag(hold_banner_, LV_OBJ_FLAG_HIDDEN);
        }
    }

    void update_hold_banner(uint32_t elapsed_ms, uint32_t total_ms) {
        if (!hold_banner_ || !hold_label_ || !hold_fill_ || !hold_track_) {
            return;
        }
        if (elapsed_ms < 250) {   // 免得轻按闪一下
            hide_hold_banner();
            return;
        }
        const auto colors = view::palette(view_model_.is_dark_mode());
        lv_obj_set_style_bg_color(hold_banner_, colors.surface, 0);
        lv_obj_set_style_border_color(hold_banner_, colors.border, 0);
        lv_obj_set_style_text_color(hold_label_, colors.text, 0);
        lv_obj_set_style_bg_color(hold_track_, colors.button, 0);
        lv_obj_set_style_bg_color(hold_fill_, colors.primary, 0);

        const float frac = elapsed_ms >= total_ms ? 1.0f
                                                  : static_cast<float>(elapsed_ms) / total_ms;
        const float remain = total_ms > elapsed_ms ? (total_ms - elapsed_ms) / 1000.0f : 0.0f;
        char text[48];
        std::snprintf(text, sizeof(text), "长按退出 %.1fs", remain);
        lv_label_set_text(hold_label_, text);
        lv_obj_set_width(hold_fill_,
                         static_cast<int32_t>(lv_obj_get_width(hold_track_) * frac));
        lv_obj_remove_flag(hold_banner_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(hold_banner_);
    }

    static bool global_key_listener(uint32_t key,
                                    const char*,
                                    bool long_pressed,
                                    void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        return controller && controller->handle_key(key, long_pressed);
    }

    static void key_release_listener(uint32_t key, const char*, void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        if (controller) {
            controller->handle_release(key);
        }
    }

    static void hold_progress_listener(uint32_t key,
                                       uint32_t elapsed_ms,
                                       uint32_t total_ms,
                                       void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        if (controller && key == LV_KEY_ESC && !backend::sign_async_running()) {
            controller->update_hold_banner(elapsed_ms, total_ms);
        }
    }

    viewmodel::BaseViewModel& view_model_;
    ThemeToggleHandler toggle_theme_;
    void* toggle_theme_data_;
    std::unique_ptr<view::widgets::Toast> toast_;
    std::unique_ptr<view::widgets::HelpPopup> help_popup_;
    lv_observer_t* help_observer_{nullptr};
    lv_obj_t* hold_banner_{nullptr};
    lv_obj_t* hold_label_{nullptr};
    lv_obj_t* hold_track_{nullptr};
    lv_obj_t* hold_fill_{nullptr};
    const lv_font_t* hold_font_{nullptr};
};

#if !USE_DESKTOP
lv_display_t* init_device_display() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#else
    auto* display = lv_linux_fbdev_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_fbdev_set_file(display, APP_FRAMEBUFFER_DEVICE) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#endif
}
#endif

} // namespace

int Application::run() {
    logger::Logger::init();
    logger::Logger::set_tag("zeroipa");

    lv_init();
    // LVGL's default lv_delay_ms is a busy-spin; give it a real sleep so the
    // main loop doesn't peg the single-core device at ~100% CPU.
    lv_delay_set_cb([](uint32_t ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    });

    AssetManager assets;
    for (const auto& root : assets.roots()) {
        LOG_INFO("asset root: {}", root.string());
    }

    viewmodel::BaseViewModel view_model;
    const std::string user_config_path = writable_config_path();
    std::string loaded_config_path = APP_CONFIG_FILE;
    if (user_config_path != APP_CONFIG_FILE) {
        std::error_code filesystem_error;
        if (std::filesystem::is_regular_file(user_config_path, filesystem_error)) {
            loaded_config_path = user_config_path;
        }
    }

    ApplicationConfig config;
    std::string config_error;
    // 机器主题先读进来：palette() 从这里取 accent 和覆盖色，后面所有界面都跟着它
    view::set_machine_theme(view::load_machine_theme());
    const auto& machine_theme = view::machine_theme();
    if (machine_theme.loaded) {
        LOG_INFO("machine theme: {} (appearance={}, accent={:06x})",
                 machine_theme.source,
                 machine_theme.dark_mode ? "dark" : "light",
                 machine_theme.accent);
    } else {
        LOG_INFO("machine theme not found; built-in palette");
    }

    // 外观三态：配置文件写的 appearance 优先，其次老的 dark_mode，最后跟随机器
    std::string appearance = "auto";
    if (load_application_config(loaded_config_path, config, config_error)) {
        if (config.has_appearance) {
            appearance = config.appearance;
        } else if (config.has_dark_mode) {
            appearance = config.dark_mode ? "dark" : "light";
        }
        LOG_INFO("loaded config: {} (appearance={})", loaded_config_path, appearance);
    } else {
        LOG_WARN("failed to load config {}: {}; using defaults", loaded_config_path, config_error);
    }
    const bool initial_dark =
        appearance == "auto" ? machine_theme.dark_mode : (appearance == "dark");
    view_model.set_dark_mode(initial_dark);

#if USE_DESKTOP
    DesktopSimulatorFrame simulator_frame(assets);
    auto* display = simulator_frame.display();
#else
    auto* display = init_device_display();
#endif
    if (!display) {
        LOG_ERROR("failed to initialize display");
        return 1;
    }

    auto* standard_font = assets.load_standard_font(14);
    view::apply_lvgl_theme(display,
                           view_model.is_dark_mode(),
                           standard_font ? standard_font : LV_FONT_DEFAULT);

#if USE_DESKTOP
    simulator_frame.bind_dark_mode(view_model.dark_mode_subject());
#endif

    ThemeToggleContext theme_toggle{appearance, &view_model, display,
                                    standard_font ? standard_font : LV_FONT_DEFAULT,
                                    &user_config_path};

    ScreenManager screen_manager(view_model, assets);
    screen_manager.start();
    ShortcutController shortcuts(view_model, assets, toggle_theme_callback, &theme_toggle);

    bool running = true;
    auto* quit_observer = lv_subject_add_observer(view_model.quit_requested_subject(),
                                                  quit_requested_observer,
                                                  &running);

    LOG_INFO("LVGL app started at {}x{}", lv_display_get_horizontal_resolution(display),
             lv_display_get_vertical_resolution(display));
    while (running
#if USE_DESKTOP
           && simulator_frame.process_events()
#endif
    ) {
        shortcuts.poll_sign();
        lv_timer_handler();
        // Yield a bit longer: on the single-core device a 5ms loop kept the CPU
        // pegged at ~99%, making SSH/launcher sluggish and exits feel frozen.
        lv_delay_ms(12);
    }

    backend::sign_async_shutdown();

    if (quit_observer) {
        lv_observer_remove(quit_observer);
    }

    return 0;
}

} // namespace app
