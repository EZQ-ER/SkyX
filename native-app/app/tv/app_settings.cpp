#include "app/tv/tv_app.hpp"

namespace xs::tv::app_detail {

void App::refresh_settings_rows() {
    const ports::PlatformCapabilities caps = platform_.capabilities();
    settings_rows_ = settings_.rows(caps.modern_decoder, caps.in_app_bluetooth_pairing,
                                    auth_.selected_cloud_region(), auth_.cloud_regions(), current_version_,
                                    caps.supports_fluid_motion, supports_1440p_);
    sync_settings_selection_locked();
}

void App::sync_controller_settings() {
    layout_atomic_ = settings_.layout;
    rumble_atomic_.store(settings_.rumble, std::memory_order_release);
    game_input_.set_layout(settings_.layout);
    shell_input_.set_layout(settings_.layout);
    const int deadzone = Settings::kDeadzonePct[std::clamp(settings_.deadzone, 0, 3)];
    game_input_.set_deadzone(deadzone);
    shell_input_.set_deadzone(deadzone);
    gamepads_.set_deadzone(deadzone);
}

void App::apply_language() {
    if (settings_.locale == 0) i18n::set_language(platform_.system_locale());
    else i18n::set_language(
        Settings::kLocaleCodes[std::clamp(settings_.locale, 0, Settings::kLocaleCount - 1)]);
}

void App::cycle_setting(int dir) {
    if (settings_focus_ < 0 || settings_focus_ >= static_cast<int>(settings_rows_.size())) return;
    const std::string &label = settings_rows_[settings_focus_].label;
    // Changing a value that Stability mode overrides turns the mode off.
    if (label == "Video quality" || label == "Maximum bitrate" || label == "Audio buffer") settings_.stability = 0;
    if (label == "Stability mode") settings_.stability ^= 1;
    else if (label == "Video quality")
        settings_.resolution = settings_.cycle_resolution(dir, platform_.capabilities().modern_decoder, supports_1440p_);
    else if (label == "Frame rate") settings_.fps_mode = (settings_.fps_mode + dir + 3) % 3;
    else if (label == "Maximum bitrate")
        settings_.bitrate =
            (settings_.bitrate + dir + Settings::kBitrateCount) % Settings::kBitrateCount;
    else if (label == "Video codec") settings_.codec_profile = (settings_.codec_profile + dir + 3) % 3;
    else if (label == "Audio buffer") settings_.audio = (settings_.audio + dir + 5) % 5;
    else if (label == "Stream language")
        settings_.locale = (settings_.locale + dir + Settings::kLocaleCount) % Settings::kLocaleCount;
    else if (label == "Performance overlay") {
        settings_.hud = (settings_.hud + dir + Settings::kHudModeCount) % Settings::kHudModeCount;
        mark_stream_dirty();
    } else if (label == "Remote buttons") {
        settings_.remote_custom ^= 1;
        if (settings_.remote_custom) open_remap_locked();
    } else if (label == "Cloud region") {
        std::vector<std::string> opts = {""};
        auto regions = auth_.cloud_regions();
        opts.insert(opts.end(), regions.begin(), regions.end());
        if (opts.size() <= 1) return;
        int cur = 0;
        for (size_t i = 0; i < opts.size(); i++)
            if (opts[i] == settings_.region) cur = static_cast<int>(i);
        cur = (cur + dir + static_cast<int>(opts.size())) % static_cast<int>(opts.size());
        settings_.region = opts[static_cast<size_t>(cur)];
        auth_.set_preferred_region(settings_.region);
        region_refresh_pending_ = true;
        request_refresh();  // let Home's background refresh re-fetch tokens/catalog for the region
        LOGI("main", "Cloud region preference: %s", settings_.region.empty() ? "Auto" : settings_.region.c_str());
    } else if (label == "Bypass region lock") {
        settings_.cycle_region_bypass(dir);
        auth_.set_region_bypass(settings_.region_bypass);
        region_refresh_pending_ = true;
        request_refresh();  // let Home's background refresh re-login with the selected bypass IP
        LOGI("main", "Region lock bypass: %s", settings_.region_bypass.c_str());
    } else if (label == "Prefer IPv6") settings_.prefer_ipv6 = (settings_.prefer_ipv6 + dir + 2) % 2;
    else if (label == "UI animations") {
        settings_.ui_animations =
            (settings_.ui_animations + dir + Settings::kUiAnimationCount) % Settings::kUiAnimationCount;
        sync_motion_tier_locked();
    } else if (label == "Startup sound") settings_.startup_sound = (settings_.startup_sound + dir + 2) % 2;
    else if (label == "High contrast") {
        settings_.high_contrast = (settings_.high_contrast + dir + 2) % 2;
        sync_accessibility_locked();
    } else if (label == "Text size") {
        settings_.text_scale =
            (settings_.text_scale + dir + Settings::kTextScaleCount) % Settings::kTextScaleCount;
        sync_accessibility_locked();
    } else if (label == "Local co-op") settings_.local_coop = (settings_.local_coop + dir + 2) % 2;
}

void App::cycle_controller_setting(int dir) {
    if (settings_focus_ < 0 || settings_focus_ >= static_cast<int>(settings_rows_.size())) return;
    const std::string &label = settings_rows_[settings_focus_].label;
    if (label == "Controller layout") settings_.layout = (settings_.layout + dir + 4) % 4;
    else if (label == "Controller deadzone") settings_.deadzone = (settings_.deadzone + dir + 4) % 4;
    else if (label == "Controller rumble") settings_.rumble = (settings_.rumble + dir + 2) % 2;
    sync_controller_settings();
}

void App::return_to_settings() {
    std::lock_guard<std::mutex> lock(m_);
    if (pair_return_screen_ == Screen::Settings) {
        screen_ = Screen::Settings;
        settings_confirm_action_ = 0;
        settings_dialog_focus_ = 1;
        settings_editing_ = false;
        close_update_dialog_locked();
        shell_.header_focused = false;
        return;
    }
    if (pair_return_screen_ == Screen::GameDetail) {
        screen_ = Screen::GameDetail;
        shell_.header_focused = false;
        return;
    }
    screen_ = (pair_return_screen_ == Screen::Library || pair_return_screen_ == Screen::Consoles)
                  ? pair_return_screen_
                  : Screen::Home;
    shell_.header_focused = false;
    shell_.header_cursor = screen_ == Screen::Library   ? screens::shell_focus::kLibrary
                             : screen_ == Screen::Consoles ? screens::shell_focus::kConsoles
                                                           : screens::shell_focus::kHome;
    shell_.overlay = screens::Overlay::None;
    shell_.confirm = screens::kConfirmNone;
    normalize_shell_focus_locked();
}

void App::open_controllers() {
    if (platform_.capabilities().in_app_bluetooth_pairing) {
        {
            std::lock_guard<std::mutex> lock(m_);
            pair_return_screen_ = (screen_ == Screen::Settings || screen_ == Screen::Library ||
                                   screen_ == Screen::Consoles || screen_ == Screen::GameDetail)
                                      ? screen_
                                      : Screen::Home;
            pair_state_ = {};
            pair_state_.can_pair = true;
            pair_state_.focus = 0;
            pair_state_.status = "Loading paired controllers\xE2\x80\xA6";
            screen_ = Screen::Pair;
            shell_.header_focused = false;
        }
        set_failure_title("Couldn\xE2\x80\x99t read paired controllers");
        run([this] { job_refresh_bt(); }, "", false);
        on_error_ok_ = [this] { open_controllers(); };
        on_error_back_ = [this] { return_to_settings(); };
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_);
        pair_return_screen_ = (screen_ == Screen::Settings || screen_ == Screen::Library ||
                               screen_ == Screen::Consoles || screen_ == Screen::GameDetail)
                                  ? screen_
                                  : Screen::Home;
        pair_state_ = {};
        pair_state_.can_pair = false;
        pair_state_.status = "Loading paired controllers\xE2\x80\xA6";
        screen_ = Screen::Pair;
        shell_.header_focused = false;
    }
    set_failure_title("Couldn\xE2\x80\x99t read paired controllers");
    run([this] { job_refresh_bt(); }, "", false);
    on_error_ok_ = [this] { open_controllers(); };
    on_error_back_ = [this] { return_to_settings(); };
}

void App::open_settings() {
    std::unique_lock<std::mutex> lock(m_);
    open_settings_locked();
}

void App::restore_defaults() {
    const bool coop_before = settings_.local_coop != 0;
    settings_.defaults();
    library_.sort = LibrarySort::Default;
    apply_filter_locked();
    auth_.set_preferred_region("");
    region_refresh_pending_ = true;
    auth_.set_region_bypass("off");
    request_refresh();
    settings_.save(storage_);
    sync_controller_settings();
    sync_motion_tier_locked();
    sync_accessibility_locked();
    apply_language();
    settings_category_ = screens::kGroupAudioVideo;
    settings_focus_ = 0;
    settings_category_focus_ = false;
    settings_editing_ = false;
    refresh_settings_rows();
    sync_settings_selection_locked();
    if (coop_before != (settings_.local_coop != 0) && stream_) {
        LOGI("input", "Local co-op preference reset to off during active session; restart required to apply input mode");
        toasts_.push("coop_restart", i18n::tr("Local co-op changed. Restart the session to apply the new input mode."),
                     clock_.monotonic_ms(), 10000);
    }
    LOGI("main", "Settings restored to defaults");
}

void App::cycle_sign_in_country_locked(int dir) {
    settings_.cycle_region_bypass(dir);
    auth_.choose_sign_in_region_bypass(settings_.region_bypass);
    settings_.save(storage_);
    refresh_settings_rows();
    LOGI("main", "Sign-in cloud country: %s", settings_.region_bypass.c_str());
}

void App::apply_cycle_settings_locked(int dir) {
    if (settings_focus_ < 0 || settings_focus_ >= static_cast<int>(settings_rows_.size())) return;
    const bool coop_before = settings_.local_coop != 0;
    cycle_setting(dir);
    cycle_controller_setting(dir);
    const bool coop_changed = coop_before != (settings_.local_coop != 0);
    apply_language();
    settings_.save(storage_);
    refresh_settings_rows();
    sync_settings_selection_locked();
    if (coop_changed && stream_) {
        LOGI("input", "Local co-op preference changed to %s during active session; restart required to apply input mode",
             settings_.local_coop ? "on" : "off");
        toasts_.push("coop_restart", i18n::tr("Local co-op changed. Restart the session to apply the new input mode."),
                     clock_.monotonic_ms(), 10000);
    }
}

void App::activate_settings_action_locked(std::unique_lock<std::mutex> &lock) {
    if (settings_focus_ < 0 || settings_focus_ >= static_cast<int>(settings_rows_.size())) return;
    const std::string label = settings_rows_[static_cast<size_t>(settings_focus_)].label;
    if (label == "Button mapping") {
        open_remap_locked();
        return;
    }
    if (label == "Controllers") {
        lock.unlock();
        open_controllers();
        return;
    }
    if (label == "Check for updates") {
        lock.unlock();
        start_manual_update_check();
        return;
    }
    if (label == "About") {
        const int64_t now = clock_.monotonic_ms();
        if (now - egg_last_press_ms_ > kestrell::kEggPressGapMs) egg_presses_ = 0;
        egg_last_press_ms_ = now;
        if (++egg_presses_ >= kestrell::kEggPresses) {
            egg_presses_ = 0;
            egg_opened_ms_ = now;
            LOGI("main", "Easter egg opened");
        }
        mark_ui_dirty();
        return;
    }
    if (label == "Sign out") {
        if (application::session_is_active(session_activity_locked())) {
            toasts_.push("account_switch", i18n::tr("Quit the current game before switching accounts"),
                         clock_.monotonic_ms(), 5000);
            mark_ui_dirty();
            return;
        }
        settings_confirm_action_ = 1;
        settings_dialog_focus_ = 1;
        return;
    }
    settings_confirm_action_ = 2;
    settings_dialog_focus_ = 1;
}

void App::settings_key(UiAction k) {
    std::unique_lock<std::mutex> lock(m_);
    settings_key_locked(k, lock);
}

void App::settings_key_locked(UiAction k, std::unique_lock<std::mutex> &lock) {
    if (egg_opened_ms_ != 0) {
        const bool closes = k == UiAction::Confirm || k == UiAction::Back || k == UiAction::Exit;
        if (closes && clock_.monotonic_ms() - egg_opened_ms_ > kestrell::kEggCloseGuardMs) egg_opened_ms_ = 0;
        mark_ui_dirty();
        return;
    }
    if (remap_open_) {
        remap_key_locked(k);
        return;
    }
    if (update_dialog_ != screens::update_dialog::kNone) {
        if (k == UiAction::Left || k == UiAction::Right) {
            if (screens::update_dialog::two_buttons(update_dialog_)) update_dialog_focus_ ^= 1;
        } else if (k == UiAction::Back || k == UiAction::Exit) {
            close_update_dialog_locked();
        } else if (k == UiAction::Confirm) {
            activate_update_dialog_locked(lock);
        }
        return;
    }
    if (settings_confirm_action_ != 0) {
        if (k == UiAction::Left || k == UiAction::Right) {
            settings_dialog_focus_ ^= 1;
        } else if (k == UiAction::Back || k == UiAction::Exit) {
            settings_confirm_action_ = 0;
            settings_dialog_focus_ = 1;
        } else if (k == UiAction::Confirm) {
            const int action = settings_confirm_action_;
            const bool do_it = settings_dialog_focus_ == 0;
            settings_confirm_action_ = 0;
            settings_dialog_focus_ = 1;
            if (do_it) {
                if (action == 1) {
                    lock.unlock();
                    sign_out();
                } else if (action == 2) {
                    restore_defaults();
                }
            }
        }
        return;
    }

    if (!settings_rows_.empty()) sync_settings_selection_locked();
    std::vector<application::SettingsRowMeta> meta;
    meta.reserve(settings_rows_.size());
    for (const auto &row : settings_rows_) meta.push_back({row.group, row.action, row.toggle});

    application::SettingsNavState nav{settings_category_, settings_focus_, settings_category_focus_,
                                      settings_editing_};
    const auto outcome =
        application::step_settings_navigation(nav, meta, screens::kSettingCategories, k);
    settings_category_ = nav.category;
    settings_focus_ = nav.focus;
    settings_category_focus_ = nav.category_focus;
    settings_editing_ = nav.editing;

    switch (outcome) {
        case application::SettingsNavOutcome::CloseSettings:
            settings_.save(storage_);
            LOGI("main", "Settings saved: max %u kbit/s, audio %d ms, %s, fps %s, locale %s, hud %d, codec %s, ipv6 %d, coop %d, region %s",
                 Settings::kBitrates[std::clamp(settings_.bitrate, 0, Settings::kBitrateCount - 1)],
                 Settings::kAudio[std::clamp(settings_.audio, 0, Settings::kAudioCount - 1)],
                 Settings::kResolutions[std::clamp(settings_.resolution, 0, Settings::kResolutionCount - 1)],
                 settings_.fps_label(platform_.capabilities().modern_decoder).c_str(),
                 Settings::kLocales[std::clamp(settings_.locale, 0, Settings::kLocaleCount - 1)], settings_.hud,
                 Settings::kCodecCodes[std::clamp(settings_.codec_profile, 0, 2)], settings_.prefer_ipv6,
                 settings_.local_coop, settings_.region.empty() ? "auto" : settings_.region.c_str());
            if (session_overlay_ && stream_ && (k == UiAction::Back || k == UiAction::Exit)) {
                lock.unlock();
                resume_session();
                return;
            }
            close_settings_locked();
            return;
        case application::SettingsNavOutcome::CyclePrev:
            apply_cycle_settings_locked(-1);
            return;
        case application::SettingsNavOutcome::CycleNext:
        case application::SettingsNavOutcome::ToggleImmediate:
            apply_cycle_settings_locked(1);
            return;
        case application::SettingsNavOutcome::TriggerAction:
            activate_settings_action_locked(lock);
            return;
        case application::SettingsNavOutcome::None:
            return;
    }
}

void App::open_remap_locked() {
    remap_open_ = true;
    remap_waiting_ = false;
    remap_focus_ = 0;
    settings_editing_ = false;
}

void App::remap_key_locked(UiAction k) {
    if (remap_waiting_) {
        if (k == UiAction::Back || k == UiAction::Exit || k == UiAction::Confirm) remap_waiting_ = false;
        return;
    }
    if (k == UiAction::Back || k == UiAction::Exit) {
        remap_open_ = false;
        settings_.save(storage_);
    } else if (k == UiAction::Up) {
        remap_focus_ = screens::remap_step(remap_focus_, 0, -1);
    } else if (k == UiAction::Down) {
        remap_focus_ = screens::remap_step(remap_focus_, 0, 1);
    } else if (k == UiAction::Left) {
        remap_focus_ = screens::remap_step(remap_focus_, -1, 0);
    } else if (k == UiAction::Right) {
        remap_focus_ = screens::remap_step(remap_focus_, 1, 0);
    } else if (k == UiAction::Confirm) {
        activate_remap_locked(remap_focus_);
    }
}

void App::activate_remap_locked(int item) {
    remap_focus_ = item;
    if (item == screens::kRemapReset) {
        for (int &key : settings_.remote_keys) key = 0;
        settings_.save(storage_);
    } else if (item == screens::kRemapDone) {
        remap_open_ = false;
        settings_.save(storage_);
    } else {
        remap_waiting_ = true;
    }
}

// Raw key press while waiting: binds it. Returns false when the normal handler should run
// (Back and Exit cancel).
bool App::capture_remap_key(const SDL_KeyboardEvent &k) {
    std::lock_guard<std::mutex> lock(m_);
    if (screen_ != Screen::Settings || !remap_open_ || !remap_waiting_) return false;
    const int sc = static_cast<int>(k.keysym.scancode);
    const int sym = static_cast<int>(k.keysym.sym);
    const UiAction act = platform_.map_key(sc, sym);
    if (act == UiAction::Back || act == UiAction::Exit || platform_.is_stream_menu_key(sc, sym)) return false;
    if (k.repeat) return true;
    const int key = remote_key_id(sc, sym);
    // Arrows stay on the D-pad: keep waiting for another key.
    if (key <= 0 || Settings::is_dpad_bit(platform_.map_stream_pad_key(sc, sym))) return true;
    settings_.bind_remote(screens::remap_target(remap_focus_), key);
    settings_.save(storage_);
    remap_waiting_ = false;
    LOGI("input", "Remote key %d bound to %s", key,
         Settings::kRemoteTargetNames[screens::remap_target(remap_focus_)]);
    return true;
}

std::string App::remote_key_name(int key) const {
    const bool sym_only = key >= 0x10000;
    const int sc = sym_only ? 0 : key;
    const int sym = sym_only ? key - 0x10000 : 0;
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return std::to_string(sc - SDL_SCANCODE_1 + 1);
    if (sc == SDL_SCANCODE_0) return "0";
    if (sc == SDL_SCANCODE_RETURN) return "OK";
    switch (platform_.map_stream_pad_key(sc, sym)) {
        case GamepadButton::kUp: return "Arrow Up";
        case GamepadButton::kDown: return "Arrow Down";
        case GamepadButton::kLeft: return "Arrow Left";
        case GamepadButton::kRight: return "Arrow Right";
        case GamepadButton::kA: return "Green";
        case GamepadButton::kB: return "Back / Red";
        case GamepadButton::kX: return "Blue";
        case GamepadButton::kY: return "Yellow";
        case GamepadButton::kMenu: return "CH+";
        case GamepadButton::kView: return "CH-";
        default: break;
    }
    const char *name = sc ? SDL_GetScancodeName(static_cast<SDL_Scancode>(sc)) : "";
    return name && *name ? std::string(name) : "Key " + std::to_string(sc ? sc : sym);
}

screens::RemapView App::remap_view() const {
    screens::RemapView v;
    v.focus = remap_focus_;
    v.waiting = remap_waiting_;
    static const char *const defaults[Settings::kRemoteTargets] = {"", "Arrow Up", "Arrow Down", "Arrow Left",
        "Arrow Right", "OK", "Back / Red", "Blue", "Yellow", "CH+", "CH-", "", "", "", "", "", "", "", "", "0"};
    for (int t = 1; t < Settings::kRemoteTargets; t++) {
        if (settings_.remote_keys[t]) {
            v.keys[t] = remote_key_name(settings_.remote_keys[t]);
            v.custom[t] = true;
            continue;
        }
        v.keys[t] = defaults[t];
        for (int other : settings_.remote_keys)
            if (other && remote_key_name(other) == defaults[t]) v.keys[t].clear();
    }
    return v;
}

}  // namespace xs::tv::app_detail
