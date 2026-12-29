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
    std::puts("playtime: all checks passed");
    return 0;
}
