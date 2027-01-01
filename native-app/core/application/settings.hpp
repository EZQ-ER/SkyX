// Pure user settings state and policy (no file I/O, JSON or UI labels).
#pragma once

#include <cstdint>
#include <string>

namespace xs {

inline constexpr const char *kAppVersion = "2.0.0";

struct SettingsState {
    static constexpr unsigned kBitrates[] = {0, 30000, 25000, 20000, 15000, 10000, 8000, 5000, 3000, 2000, 1000};  // kbit/s; 0 = Auto
    static constexpr int kAudio[] = {20, 40, 60, 80, 100};                         // ms
    static constexpr const char *kResolutions[] = {"Auto", "720p", "1080p", "1080p HQ", "1440p"};
    static constexpr const char *kResolutionCodes[] = {"auto", "720p", "1080p", "1080p-hq", "1440p"};
    static constexpr const char *kFps[] = {"Auto", "60 fps", "30 fps"};
    static constexpr const char *kLocales[] = {"System", "en-US", "nl-NL", "de-DE", "fr-FR", "es-ES",
                                               "it-IT", "tr-TR", "pt-PT", "pl-PL", "el-GR", "zh-CN", "hi-IN"};
    static constexpr const char *kLocaleCodes[] = {"system", "en-US", "nl-NL", "de-DE", "fr-FR", "es-ES",
                                                   "it-IT", "tr-TR", "pt-PT", "pl-PL", "el-GR", "zh-CN", "hi-IN"};
    static constexpr int kLocaleCount = static_cast<int>(sizeof(kLocales) / sizeof(kLocales[0]));
    static constexpr const char *kLayouts[] = {"Xbox standard", "Swap A/B", "Swap X/Y", "Swap A/B + X/Y"};
    static constexpr const char *kDeadzones[] = {"Off", "4%", "8%", "15%"};
    static constexpr int kDeadzonePct[] = {0, 4, 8, 15};
    static constexpr const char *kCodecLabels[] = {"Auto", "Compatibility", "Higher quality"};
    static constexpr const char *kCodecCodes[] = {"auto", "compat", "high"};
    static constexpr const char *kUiAnimationCodes[] = {"auto", "smooth", "reduced", "minimal"};
    static constexpr const char *kTextScales[] = {"Normal", "Large", "Extra large"};
    static constexpr const char *kHudModes[] = {"Off", "Compact", "Detailed", "Advanced"};
    static constexpr const char *kHudModeCodes[] = {"off", "compact", "detailed", "advanced"};
    static constexpr int kHudModeCount = 4;
    static constexpr const char *kLibrarySortCodes[] = {"default", "alphabetical", "recently_added",
                                                        "favorites_first", "owned_first"};
    static constexpr int kLibrarySortCount = 5;
    static constexpr const char *kRegionBypassLabels[] = {"Off", "Brazil", "Germany", "Japan",
                                                         "Korea", "Poland", "United Kingdom", "United States"};
    static constexpr const char *kRegionBypassCodes[] = {"off", "br", "de", "jp", "kr", "pl", "gb", "us"};
    static constexpr const char *kAdaptiveBitrateLabels[] = {"Balanced (Auto)", "Performance", "Quality (Fixed)"};
    static constexpr const char *kAdaptiveBitrateCodes[] = {"balanced", "performance", "quality"};
    static constexpr int kAdaptiveBitrateCount = 3;
    static constexpr int kResolutionCount = 5;
    static constexpr int kBitrateCount = 11;
    static constexpr int kAudioCount = 5;
    static constexpr int kUiAnimationCount = 4;
    static constexpr int kTextScaleCount = 3;
    static constexpr int kRegionBypassCount = 8;

    int bitrate = 0;           // index into kBitrates
    int adaptive_bitrate = 0;  // 0 Balanced (Auto), 1 Performance, 2 Quality (Fixed)
    int video_sharpening = 0;  // 0 off, 1 on (GLES2 clarity sharpening filter for 1080p on 4K TVs)
    int audio = 1;       // index into kAudio
    int resolution = 0;  // 0 Auto, 1 720p, 2 1080p, 3 1080p HQ (Tizen), 4 1440p (modern TV only)
    int fps_mode = 0;    // 0 Auto, 1 60 fps, 2 30 fps
    int locale = 0;      // index into kLocales
    int hud = 0;         // 0 off, 1 compact, 2 detailed, 3 advanced (in-stream performance overlay)
    int layout = 0;      // index into kLayouts
    int deadzone = 0;    // index into kDeadzones (Off matches official raw axes)
    int rumble = 1;      // 0 off, 1 on (controller haptic/rumble output)
    int logs = 0;        // on-stream session log overlay
    int codec_profile = 0;  // 0 Auto, 1 Compatibility (baseline), 2 Higher quality (High/Main first)
    int ui_animations = 0;  // 0 Auto, 1 Full (smooth), 2 Reduced, 3 Minimal
    int startup_sound = 1;  // 0 off, 1 on (procedural boot chime during BootIntro)
    int high_contrast = 0;  // 0 off, 1 stronger borders, muted text and focus rings
    int text_scale = 0;     // 0 normal, 1 large (1.14x), 2 extra large (1.28x) UI text scale
    int prefer_ipv6 = 0;    // 0 off, 1 prefer IPv6 server candidates
    int local_coop = 0;     // 0 off: V2 aggregates all pads on slot 0; 1 on: legacy per-controller slots
    int library_sort = 0;   // 0 Default, 1 A-Z, 2 Recently added, 3 Favorites first, 4 Owned first
    int stability = 0;      // 0 off, 1 on: overrides resolution, bitrate and audio buffer for weak links
    std::string region;     // preferred xCloud region name, empty = Auto
    std::string region_bypass = "off";  // stable code into kRegionBypassCodes

    // TV remote remapping: each gamepad control can be bound to any one remote key.
    // Bits above 15 are remote-only analog targets. Index 0 is "None".
    static constexpr int kRemoteTargets = 20;
    static constexpr const char *kRemoteTargetNames[] = {"None", "D-pad Up", "D-pad Down", "D-pad Left",
        "D-pad Right", "A", "B", "X", "Y", "Menu", "View", "LB", "RB", "LT", "RT", "Left stick click",
        "Right stick click", "Left stick left", "Left stick right", "Xbox button"};
    static constexpr uint32_t kRemoteTargetBits[] = {0, 256, 512, 1024, 2048, 16, 32, 64, 128, 4, 8, 4096,
        8192, 1u << 16, 1u << 17, 16384, 32768, 1u << 18, 1u << 19, 2};

    int remote_custom = 0;  // 0 Default, 1 Custom
    int remote_keys[kRemoteTargets] = {};  // key id bound to each target, 0 = not bound

    // The D-pad always stays on the remote's arrows: targets 1-4 cannot be bound, and arrow
    // keys cannot be given to another control.
    static constexpr bool is_dpad_target(int target) { return target >= 1 && target <= 4; }
    static constexpr bool is_dpad_bit(uint32_t bit) { return bit == 256 || bit == 512 || bit == 1024 || bit == 2048; }

    // A key drives one control only, so binding it removes it from any other control.
    void bind_remote(int target, int key) {
        if (target <= 0 || target >= kRemoteTargets || is_dpad_target(target) || key <= 0) return;
        for (int &k : remote_keys)
            if (k == key) k = 0;
        remote_keys[target] = key;
    }

    uint32_t remap_remote(uint16_t default_bit, int key) const {
        if (remote_custom && key > 0 && !is_dpad_bit(default_bit))
            for (int i = 1; i < kRemoteTargets; i++)
                if (remote_keys[i] == key) return kRemoteTargetBits[i];
        return default_bit;
    }

    void defaults() { *this = SettingsState{}; }

    // Steps region_bypass through kRegionBypassCodes, wrapping at both ends.
    void cycle_region_bypass(int dir) {
        int cur = 0;
        for (int i = 0; i < kRegionBypassCount; i++)
            if (region_bypass == kRegionBypassCodes[i]) cur = i;
        region_bypass = kRegionBypassCodes[(cur + dir + kRegionBypassCount) % kRegionBypassCount];
    }

    bool resolve_motion_fluid(bool modern_decoder) const {
        if (ui_animations == 1) return true;
        if (ui_animations == 2 || ui_animations == 3) return false;
        return modern_decoder;
    }

    // Stability mode never rewrites the stored choices, so switching it off restores them.
    static constexpr unsigned kStabilityKbps = 5000;
    static constexpr int kStabilityAudioMs = 100;
    unsigned effective_kbps() const {
        const unsigned cap = kBitrates[bitrate < 0 || bitrate >= kBitrateCount ? 0 : bitrate];
        if (stability && (cap == 0 || cap > kStabilityKbps)) return kStabilityKbps;
        return cap;
    }
    int effective_audio_ms() const {
        if (stability) return kStabilityAudioMs;
        return kAudio[audio < 0 || audio >= kAudioCount ? 1 : audio];
    }
    int effective_fps(bool modern) const {
        if (!modern) return 30;
        return fps_mode == 2 ? 30 : 60;
    }
    int effective_resolution(bool modern, bool supports_1440p = true) const {
        if (stability) return 1;  // 720p
        if (resolution == 4) return modern && supports_1440p ? 4 : 2;  // not every TV can request 1440p
        return resolution < 0 || resolution >= kResolutionCount ? 0 : resolution;
    }
    bool effective_hd(bool console, bool modern) const {
        if (console && !modern) return false;
        const int r = effective_resolution(modern);
        if (r >= 2) return true;
        if (r == 1) return false;
        return modern;
    }
    bool effective_hq(bool console, bool modern) const {
        if (console && !modern) return false;
        return !stability && resolution == 3;
    }
    bool effective_1440p(bool modern) const { return !stability && resolution == 4 && modern; }
    const char *resolution_alias() const {
        switch (stability ? 1 : resolution) {
            case 4: return "1440";
            case 3: return "1080HQ";
            case 2: return "1080";
            case 1: return "720";
            default: return "Auto";
        }
    }
    int cycle_resolution(int dir, bool modern, bool supports_1440p = true) const {
        const bool allow_1440p = modern && supports_1440p;
        const int count = allow_1440p ? kResolutionCount : kResolutionCount - 1;
        int cur = (!allow_1440p && resolution >= 4) ? 2 : resolution;
        if (cur < 0 || cur >= count) cur = 0;
        return (cur + dir + count) % count;
    }
};

}  // namespace xs
