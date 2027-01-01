// Pure in-stream live performance HUD telemetry model and formatter (Off / Compact / Detailed / Advanced).
// Zero SDL, OS, clock or I/O dependencies; host-testable and safe against secret/host leaks.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "application/hud_format.hpp"
#include "domain/stats.hpp"

namespace xs::application {

enum class HudSeverity : uint8_t { Neutral = 0, Healthy = 1, Warning = 2, Critical = 3 };

struct HudMetric {
    std::string label;
    std::string value;
    HudSeverity severity = HudSeverity::Neutral;
};

struct StreamHudView {
    int mode = 0;  // 0 = Off, 1 = Compact, 2 = Detailed, 3 = Advanced
    std::vector<HudMetric> primary;
    std::vector<HudMetric> secondary;
    std::vector<std::vector<HudMetric>> advanced;  // extra rows, Advanced mode only

    bool visible() const { return mode > 0 && !primary.empty(); }
};

// Rolling 1-second FPS and bitrate estimator from cumulative transport counters.
struct StreamHudSampler {
    bool has_baseline = false;
    bool has_sample = false;  // true once a real >=250 ms rolling window completed
    int64_t last_ms = 0;
    uint64_t last_frames = 0;
    uint64_t last_bytes = 0;
    double recent_fps = -1.0;          // <0 until first rolling window completes; >=0.0 once sampled
    double recent_bitrate_kbps = -1.0; // <0 until first rolling window completes; >=0.0 once sampled

    void reset() { *this = StreamHudSampler{}; }

    void update(int64_t now_ms, uint64_t video_frames, uint64_t video_bytes) {
        if (!has_baseline) {
            has_baseline = true;
            last_ms = now_ms;
            last_frames = video_frames;
            last_bytes = video_bytes;
            return;
        }
        const int64_t dt_ms = now_ms - last_ms;
        if (dt_ms < 250) return;
        const double dt_s = static_cast<double>(dt_ms) / 1000.0;
        const uint64_t df = video_frames >= last_frames ? (video_frames - last_frames) : 0;
        const uint64_t db = video_bytes >= last_bytes ? (video_bytes - last_bytes) : 0;
        recent_fps = static_cast<double>(df) / dt_s;
        recent_bitrate_kbps = (static_cast<double>(db) * 8.0) / (dt_s * 1000.0);
        has_sample = true;
        last_ms = now_ms;
        last_frames = video_frames;
        last_bytes = video_bytes;
    }
};

namespace hud_detail {

// Rejects hostnames (e.g. foo.xboxlive.com), URLs, IPs and secret-looking tokens while
// allowing clean labels like "weu", "ndl-webos5" and codec versions like "H.264 Main L4.2".
inline std::string sanitize_hud_label(const std::string &raw, size_t max_len, bool allow_version_dots) {
    std::string clean = sanitize_label(raw, max_len);
    if (clean.empty()) return {};
    if (!allow_version_dots) {
        if (clean.find('.') != std::string::npos) return {};
        return clean;
    }
    for (size_t i = 0; i < clean.size(); i++) {
        if (clean[i] != '.') continue;
        // Version dots only precede a digit (e.g. H.264, L4.2); ".com"/".local" are hostnames.
        if (i + 1 >= clean.size() || !std::isdigit(static_cast<unsigned char>(clean[i + 1]))) return {};
    }
    return clean;
}

inline std::string format_kbps_as_mbps(double kbps, bool allow_zero = false) {
    if (!std::isfinite(kbps) || kbps < 0.0 || (!allow_zero && kbps <= 0.0)) return "--";
    if (kbps == 0.0) return "0.0 Mbps";
    const double tenths_d = std::round(kbps / 100.0);
    const uint32_t tenths = tenths_d < 1.0 ? 1u : static_cast<uint32_t>(std::min(tenths_d, 9999.0));
    return fixed1(tenths) + " Mbps";
}

inline std::string size_text(uint32_t width, uint32_t height) {
    if (width == 0 || height == 0) return "--";
    return std::to_string(width) + "x" + std::to_string(height);
}

// Video, network and pipeline rows. Counters marked "total" are cumulative for the session;
// the rest describe the latest measurement window.
inline std::vector<std::vector<HudMetric>> advanced_rows(const StreamStats &s) {
    const auto neutral = [](const char *label, std::string value) {
        return HudMetric{label, std::move(value), HudSeverity::Neutral};
    };
    // Any non-zero count is worth a warning colour.
    const auto count = [](const char *label, uint64_t n) {
        return HudMetric{label, std::to_string(n), n == 0 ? HudSeverity::Healthy : HudSeverity::Warning};
    };
    const WindowMetrics &w = s.window;
    const bool has_window = w.arrival_packets > 0;
    const auto ms = [](uint64_t v) { return std::to_string(v) + " ms"; };

    std::string cap = "--";
    if (s.effective_cap_kbps > 0)
        cap = format_kbps_as_mbps(s.effective_cap_kbps) + (s.cap_reason == CapReason::User ? " User" : " Auto");
    std::string key_age = "--";
    if (s.keyframe_age_valid) key_age = fixed1((s.keyframe_age_ms + 50) / 100) + " s";

    const char *link = s.link_hint == LinkHint::Ethernet ? "Ethernet"
                       : s.link_hint == LinkHint::Wifi   ? "Wi-Fi"
                                                         : "--";
    std::string audio_feed = "--";
    if (s.audio_feed.avg_us >= 0)
        audio_feed = fixed1(static_cast<uint32_t>(std::min<int64_t>((s.audio_feed.avg_us + 50) / 100, 99999))) + " ms";

    return {
        {neutral("VIDEO", s.delivered_resolution_valid ? size_text(s.delivered_width, s.delivered_height) : "--"),
         neutral("REQUESTED", size_text(s.requested_width, s.requested_height)), neutral("CAP", cap),
         neutral("KEYFRAME AGE", key_age), neutral("FRAME QUEUE", std::to_string(s.frame_queue))},
        {neutral("INPUT PING", s.input_rtt_ms_valid() ? ms(s.input_rtt_ms()) : "--"),
         neutral("GAP P95", has_window ? ms(w.p95_gap_ms) : "--"),
         neutral("GAP MAX", has_window ? ms(w.max_gap_ms) : "--"), neutral("LINK", link),
         neutral("RX BUFFER", s.receive_buffer_kib ? std::to_string(s.receive_buffer_kib) + " KiB" : "--")},
        {count("LOST", w.lost), neutral("RECOVERED", std::to_string(w.recovered)), count("NACK", w.nacks),
         count("PLI", w.plis), neutral("AUDIO FEED", audio_feed),
         count("DROPS total", s.resync_dropped_frames + s.video_queue_overflows + s.video_queue_oversize),
         count("AUDIO DROPS total", s.audio_queue_drops)},
    };
}

}  // namespace hud_detail

inline StreamHudView format_stream_hud(const StreamStats &stats, double elapsed_s, double recent_fps, int mode,
                                       double recent_bitrate_kbps = -1.0) {
    StreamHudView view;
    if (mode <= 0) return view;
    view.mode = std::min(mode, 3);

    // 1. Resolution + live FPS (e.g. "1080p 60 fps"); genuine 0.0 rolling sample stays 0 fps.
    const uint32_t height = (stats.delivered_resolution_valid && stats.delivered_height > 0)
                                ? stats.delivered_height
                                : stats.requested_height;
    const bool has_recent_fps = std::isfinite(recent_fps) && recent_fps >= 0.0;
    double fps = has_recent_fps ? recent_fps : -1.0;
    if (!has_recent_fps && std::isfinite(elapsed_s) && elapsed_s > 0.0 && stats.video_frames > 0) {
        fps = static_cast<double>(stats.video_frames) / elapsed_s;
    }
    std::string res_fps;
    if (height > 0) res_fps = std::to_string(height) + "p ";
    if (fps >= 0.0) {
        const long rounded = std::lround(std::min(fps, 240.0));
        res_fps += std::to_string(rounded) + " fps";
    } else {
        res_fps += "-- fps";
    }
    const HudSeverity fps_sev = fps < 0.0 ? HudSeverity::Neutral
                                          : (fps >= 24.0 ? HudSeverity::Healthy
                                                         : (fps > 0.0 ? HudSeverity::Warning
                                                                      : HudSeverity::Critical));
    view.primary.push_back({"", std::move(res_fps), fps_sev});

    // 2. PING: network round trip (ICE STUN, data-channel SRTT until the first STUN sample).
    // Input acknowledgement time includes server processing and is shown only in the Guide detail.
    if (stats.rtt_valid) {
        const HudSeverity sev = stats.rtt_ms <= 60 ? HudSeverity::Healthy
                                                   : (stats.rtt_ms <= 120 ? HudSeverity::Warning
                                                                          : HudSeverity::Critical);
        view.primary.push_back({"PING", std::to_string(stats.rtt_ms) + " ms", sev});
    } else {
        view.primary.push_back({"PING", "--", HudSeverity::Neutral});
    }

    // 3. BR (live bitrate Mbps from rolling delta or elapsed bytes, with effective_cap_kbps fallback).
    double kbps = -1.0;
    bool live_bitrate = false;
    const bool has_recent_bitrate = std::isfinite(recent_bitrate_kbps) && recent_bitrate_kbps >= 0.0;
    if (has_recent_bitrate) {
        kbps = recent_bitrate_kbps;
        live_bitrate = true;
    } else if (std::isfinite(elapsed_s) && elapsed_s > 0.0 && stats.video_bytes > 0) {
        kbps = (static_cast<double>(stats.video_bytes) * 8.0) / (elapsed_s * 1000.0);
        live_bitrate = true;
    } else if (stats.effective_cap_kbps > 0) {
        kbps = static_cast<double>(stats.effective_cap_kbps);
    }
    const HudSeverity br_sev = !live_bitrate ? HudSeverity::Neutral
                                             : (kbps > 0.0 ? HudSeverity::Healthy : HudSeverity::Warning);
    view.primary.push_back({"BR", hud_detail::format_kbps_as_mbps(kbps, has_recent_bitrate), br_sev});

    // 4. LOSS (window.loss_permille formatted as %, amber/red when > 1%).
    const WindowMetrics &w = stats.window;
    const bool has_rtp = w.packets > 0 || w.missing > 0 || w.lost > 0 || w.recovered > 0 || w.rtx > 0 ||
                         w.nacks > 0 || w.plis > 0 || w.arrival_packets > 0 || w.loss_permille > 0;
    if (has_rtp) {
        const HudSeverity sev = w.loss_permille <= 10 ? HudSeverity::Healthy
                                                      : (w.loss_permille <= 30 ? HudSeverity::Warning
                                                                               : HudSeverity::Critical);
        view.primary.push_back({"LOSS", fixed1(w.loss_permille) + "%", sev});
    } else {
        view.primary.push_back({"LOSS", "--", HudSeverity::Neutral});
    }

    if (view.mode < 2) return view;

    // Detailed row 2: FEED, JITTER, CODEC, REGION / BACKEND.
    if (stats.video_feed.avg_us >= 0) {
        const uint64_t tenths_u64 = static_cast<uint64_t>((stats.video_feed.avg_us + 50) / 100);
        const uint32_t tenths = static_cast<uint32_t>(std::min<uint64_t>(tenths_u64, 99999));
        const HudSeverity sev = tenths < 160 ? HudSeverity::Healthy
                                             : (tenths < 330 ? HudSeverity::Warning : HudSeverity::Critical);
        view.secondary.push_back({"FEED", fixed1(tenths) + " ms", sev});
    } else {
        view.secondary.push_back({"FEED", "--", HudSeverity::Neutral});
    }

    if (w.arrival_packets > 0) {
        const HudSeverity sev = w.jitter_ms <= 10 ? HudSeverity::Healthy
                                                  : (w.jitter_ms <= 25 ? HudSeverity::Warning
                                                                       : HudSeverity::Critical);
        view.secondary.push_back({"JITTER", std::to_string(w.jitter_ms) + " ms", sev});
    } else {
        view.secondary.push_back({"JITTER", "--", HudSeverity::Neutral});
    }

    const std::string codec = hud_detail::sanitize_hud_label(stats.video_codec, 20, true);
    view.secondary.push_back({"CODEC", codec.empty() ? "--" : codec, HudSeverity::Neutral});

    const std::string region = hud_detail::sanitize_hud_label(stats.region, 18, false);
    const std::string backend = hud_detail::sanitize_hud_label(stats.backend, 18, false);
    if (!region.empty()) view.secondary.push_back({"REGION", region, HudSeverity::Neutral});
    if (!backend.empty()) view.secondary.push_back({"BACKEND", backend, HudSeverity::Neutral});
    if (region.empty() && backend.empty()) {
        view.secondary.push_back({"REGION", "--", HudSeverity::Neutral});
    }

    if (view.mode >= 3) view.advanced = hud_detail::advanced_rows(stats);

    return view;
}

}  // namespace xs::application
