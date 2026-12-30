// Account cloud playtime, as reported by Xbox content access (protobuf).
#pragma once
#include <cstdint>
#include <string>

namespace xs {
namespace playtime_detail {
inline bool varint(const std::string &b, size_t &p, uint64_t &v) {
    v = 0;
    for (int s = 0; s < 70 && p < b.size(); s += 7) {
        const auto c = static_cast<unsigned char>(b[p++]);
        if (s < 64) v |= static_cast<uint64_t>(c & 0x7f) << s;
        if (!(c & 0x80)) return true;
    }
    return false;
}
// Calls fn(field, varint_value, bytes) for each varint or length-delimited field.
template <typename Fn> void each(const std::string &b, Fn fn) {
    size_t p = 0;
    uint64_t tag = 0, v = 0;
    while (p < b.size() && varint(b, p, tag)) {
        const int wire = static_cast<int>(tag & 7), no = static_cast<int>(tag >> 3);
        if (wire == 0 && varint(b, p, v)) fn(no, v, std::string());
        else if (wire == 2 && varint(b, p, v) && v <= b.size() - p) { fn(no, 0, b.substr(p, v)); p += v; }
        else if (wire == 1) p += 8;
        else if (wire == 5) p += 4;
        else return;
    }
}
inline std::string duration(int64_t s) {
    const int64_t m = s / 60;
    return m >= 60 ? std::to_string(m / 60) + "h " + std::to_string(m % 60) + "m" : std::to_string(m) + " min";
}
}  // namespace playtime_detail

constexpr int kPlaytimeUnknown = -1;
constexpr int kPlaytimeUnlimited = -2;
// Length of one free, ad-supported cloud session.
constexpr int kFreeSessionSeconds = 30 * 60;

struct CloudPlaytime {
    std::string label;                 // empty when the answer carries no playtime
    int seconds = kPlaytimeUnknown;    // time left, or one of the constants above
    bool free_ads = false;             // the next session is a free, ad-supported one
};

// Response field 3 = map<puid, {2: monthly, 3: bought, 4: ad-supported}>, each {2: remaining seconds, -1 = no limit}.
inline CloudPlaytime cloud_playtime(const std::string &body) {
    using playtime_detail::each;
    int64_t paid = 0, ads = 0;
    bool has_paid = false, has_ads = false, unlimited = false, done = false;
    each(body, [&](int no, uint64_t, const std::string &entry) {
        if (no != 3 || done) return;
        each(entry, [&](int key, uint64_t, const std::string &program) {
            if (key != 2) return;
            done = true;
            each(program, [&](int kind, uint64_t, const std::string &time) {
                if (kind < 2 || kind > 4) return;
                int32_t left = 0;
                each(time, [&](int f, uint64_t v, const std::string &) {
                    if (f == 2) left = static_cast<int32_t>(v);
                });
                if (kind == 4) { has_ads = true; ads = left; return; }
                has_paid = true;
                if (left < 0) unlimited = true;
                else paid += left;
            });
        });
    });
    auto clamp = [](int64_t s) { return static_cast<int>(s > 2000000000 ? 2000000000 : s); };
    if (unlimited) return {"Cloud time: unlimited", kPlaytimeUnlimited};
    if (has_paid && (paid > 0 || !has_ads))
        return {"Cloud time left: " + playtime_detail::duration(paid), clamp(paid)};
    if (has_ads && ads >= 0)
        return {"Free with ads: " + playtime_detail::duration(ads) + " left", clamp(ads), true};
    return {"", kPlaytimeUnknown, has_ads};
}

inline std::string playtime_label(const std::string &body) { return cloud_playtime(body).label; }

// The Guide menu shows only figures the service reported, never one counted down locally. The
// session's latest figure wins (0 = none yet); otherwise the account's last good answer, which
// may be kPlaytimeUnknown or kPlaytimeUnlimited.
inline int reported_playtime_seconds(int session_s, int account_s) {
    return session_s > 0 ? session_s : account_s;
}

// The limit to count down from in a session: the service's figure when it sent one, else the fixed
// free-session length. 0 = no known limit.
inline int session_limit_seconds(int reported_s, bool free_ads) {
    return reported_s > 0 ? reported_s : free_ads ? kFreeSessionSeconds : 0;
}

// Low-time warnings at 10, 5 and 1 minutes. Returns the minutes to announce, or 0 for nothing.
// `level` remembers how many thresholds were already passed during this stream.
inline int playtime_warning_minutes(int seconds_left, int &level) {
    if (seconds_left < 0) return 0;
    const int now = seconds_left <= 60 ? 3 : seconds_left <= 300 ? 2 : seconds_left <= 600 ? 1 : 0;
    const bool announce = now > level && seconds_left > 0;
    level = now;
    return announce ? (seconds_left + 59) / 60 : 0;
}

// The gameplay time pill hides itself. It appears for 5 seconds when the stream starts (or when the
// time first becomes known) and again at 10, 5 and 1 minutes left. The SkyX menu shows it always.
struct TimePillTimer {
    static constexpr int64_t kShowMs = 5000;
    bool started = false;
    int level = 0;
    int64_t until_ms = 0;

    // Returns whether the pill is visible now. -1 and 0 mean there is nothing to show; -2 is unlimited.
    bool update(int seconds_left, int64_t now_ms) {
        if (seconds_left == kPlaytimeUnknown || seconds_left == 0) return false;
        const int crossed = playtime_warning_minutes(seconds_left, level);
        if (!started || crossed > 0) until_ms = now_ms + kShowMs;
        started = true;
        return now_ms < until_ms;
    }
};
}  // namespace xs
