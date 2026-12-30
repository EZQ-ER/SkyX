// playtime_label: hand-built protobuf responses, including damaged ones.
#include <cstdint>
#include <cstdio>
#include <string>

#include "core/domain/playtime.hpp"

static int failures = 0;
static void check(const std::string &got, const std::string &want, int line) {
    if (got == want) return;
    std::fprintf(stderr, "line %d: got \"%s\", want \"%s\"\n", line, got.c_str(), want.c_str());
    ++failures;
}
#define CHECK_LABEL(body, want) check(xs::playtime_label(body), want, __LINE__)

static std::string varint(uint64_t v) {
    std::string out;
    do {
        const auto byte = static_cast<unsigned char>(v & 0x7f);
        v >>= 7;
        out += static_cast<char>(v ? byte | 0x80 : byte);
    } while (v);
    return out;
}
static std::string num(int field, int64_t v) {
    return varint(static_cast<uint64_t>(field) << 3) + varint(static_cast<uint64_t>(v));
}
static std::string msg(int field, const std::string &b) {
    return varint((static_cast<uint64_t>(field) << 3) | 2) + varint(b.size()) + b;
}
// kind: 2 monthly, 3 bought, 4 ad-supported
static std::string left(int kind, int64_t seconds) { return msg(kind, num(2, seconds)); }
static std::string response(const std::string &programs) { return msg(3, msg(2, programs)); }

int main() {
    CHECK_LABEL(response(left(2, 3600) + left(3, 1800)), "Cloud time left: 1h 30m");
    CHECK_LABEL(response(left(2, 59 * 60)), "Cloud time left: 59 min");
    CHECK_LABEL(response(left(2, -1)), "Cloud time: unlimited");
    CHECK_LABEL(response(left(2, 3600) + left(3, -1)), "Cloud time: unlimited");
    CHECK_LABEL(response(left(4, 600)), "Free with ads: 10 min left");
    CHECK_LABEL(response(left(2, 0) + left(4, 600)), "Free with ads: 10 min left");
    CHECK_LABEL(response(left(2, 120) + left(4, 600)), "Cloud time left: 2 min");
    CHECK_LABEL(response(left(2, 0)), "Cloud time left: 0 min");
    CHECK_LABEL(response(left(4, -1)), "");

    CHECK_LABEL("", "");
    CHECK_LABEL(response(""), "");
    CHECK_LABEL(msg(1, "x"), "");
    CHECK_LABEL("not a protobuf", "");
    CHECK_LABEL(std::string(32, '\xff'), "");

    // Every cut-off length must be handled without reading past the end.
    const std::string full = response(left(2, 3600) + left(4, 600));
    for (size_t n = 0; n < full.size(); ++n) CHECK_LABEL(full.substr(0, n), "");

    if (failures) return 1;
    {
        int level = 0;
        auto warn = [&](int left, int want, int line) {
            check(std::to_string(xs::playtime_warning_minutes(left, level)), std::to_string(want), line);
        };
        warn(-1, 0, __LINE__);
        warn(-2, 0, __LINE__);
        warn(3600, 0, __LINE__);
        warn(600, 10, __LINE__);
        warn(590, 0, __LINE__);
        warn(300, 5, __LINE__);
        warn(60, 1, __LINE__);
        warn(30, 0, __LINE__);
        warn(3600, 0, __LINE__);  // time was added
        warn(240, 4, __LINE__);
    }
    {
        xs::TimePillTimer pill;
        auto expect = [&](int left, int64_t now, bool want, int line) {
            check(std::to_string(pill.update(left, now)), std::to_string(want), line);
        };
        expect(-1, 0, false, __LINE__);       // time not known yet
        expect(3600, 1000, true, __LINE__);   // game start
        expect(3596, 5999, true, __LINE__);
        expect(3595, 6000, false, __LINE__);  // hidden after 5 s
        expect(600, 100000, true, __LINE__);  // 10 minutes
        expect(595, 105000, false, __LINE__);
        expect(300, 200000, true, __LINE__);  // 5 minutes
        expect(295, 205000, false, __LINE__);
        expect(60, 300000, true, __LINE__);   // 1 minute
        expect(55, 305000, false, __LINE__);
    }
    {
        xs::TimePillTimer pill;  // unlimited: game start only
        check(std::to_string(pill.update(xs::kPlaytimeUnlimited, 1000)), "1", __LINE__);
        check(std::to_string(pill.update(xs::kPlaytimeUnlimited, 6000)), "0", __LINE__);
    }
    {
        auto expect = [&](int session, int account, int want, int line) {
            check(std::to_string(xs::reported_playtime_seconds(session, account)), std::to_string(want), line);
        };
        expect(3600, 7200, 3600, __LINE__);  // the session figure wins
        expect(0, 7200, 7200, __LINE__);     // no session figure: account figure, unchanged
        expect(0, xs::kPlaytimeUnknown, xs::kPlaytimeUnknown, __LINE__);
        expect(0, xs::kPlaytimeUnlimited, xs::kPlaytimeUnlimited, __LINE__);
    }
    {
        auto expect = [&](int reported, bool free_ads, int want, int line) {
            check(std::to_string(xs::session_limit_seconds(reported, free_ads)), std::to_string(want), line);
        };
        expect(0, true, 1800, __LINE__);
        expect(900, true, 900, __LINE__);
        expect(0, false, 0, __LINE__);
        auto is_free = [&](const std::string &body, bool want, int line) {
            check(std::to_string(xs::cloud_playtime(body).free_ads), std::to_string(want), line);
        };
        is_free(response(left(4, 600)), true, __LINE__);
        is_free(response(left(2, 0) + left(4, 600)), true, __LINE__);
        is_free(response(left(4, -1)), true, __LINE__);
        is_free(response(left(2, 120) + left(4, 600)), false, __LINE__);
        is_free(response(left(2, -1) + left(4, 600)), false, __LINE__);
        is_free("", false, __LINE__);
    }
    if (failures) return 1;
    std::puts("playtime: all checks passed");
    return 0;
}
