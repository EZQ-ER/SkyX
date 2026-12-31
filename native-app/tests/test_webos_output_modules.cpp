// Host tests for pure webOS SS4S output-module parsing, version matching, selection policy,
// and active-module backend guards (no SS4S or webOS libraries required).
#include <cstdio>
#include <string>
#include <vector>

#include "webos/adapters/webos_output_modules.hpp"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
        }                                                                    \
    } while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))

static void test_version_matching() {
    using namespace xs::webos;
    CHECK_EQ(version_parts("4.10.0"), (std::vector<int>{4, 10, 0}));
    CHECK_EQ(version_parts("24.0"), (std::vector<int>{24, 0}));
    CHECK(version_matches({4, 10, 0}, "=4"));
    CHECK(version_matches({4, 0, 2}, "=4"));
    CHECK(!version_matches({5, 0, 0}, "=4"));
    CHECK(version_matches({4, 10, 0}, ">=3.5.0,<5"));
    CHECK(!version_matches({3, 4, 9}, ">=3.5.0,<5"));
    CHECK(!version_matches({5, 0, 0}, ">=3.5.0,<5"));
    CHECK(version_matches({6, 0, 1}, ">=5"));
    CHECK(version_matches({4, 10, 0}, ""));
}

static void test_ini_parsing_and_malformed_lines() {
    using namespace xs::webos;
    const std::string ini =
        "; comment line\r\n"
        "[malformed_no_close\r\n"
        "[]\r\n"
        "[ndl-webos4]\r\n"
        "video = true\r\n"
        "audio = true\r\n"
        "weight = 100\r\n"
        "os_version = =4\r\n"
        "group = ndl\r\n"
        "conflicts = lgnc, legacy-group\r\n"
        "\r\n"
        "[pulse]\r\n"
        "audio = true\r\n"
        "weight = 50\r\n"
        "[lgnc]\r\n"
        "video = true\r\n"
        "audio = true\r\n"
        "weight = 80\r\n"
        "os_version = >=3.5.0,<5\r\n"
        "[dummy]\r\n"
        "video = true\r\n"
        "audio = true\r\n"
        "weight = 999\r\n";
    auto mods = parse_module_list(ini);
    CHECK_EQ(mods.size(), size_t{4});
    CHECK_EQ(mods[0].id, std::string("ndl-webos4"));
    CHECK(mods[0].video && mods[0].audio);
    CHECK_EQ(mods[0].weight, 100);
    CHECK_EQ(mods[0].group, std::string("ndl"));
    CHECK_EQ(mods[0].conflicts.size(), size_t{2});
    CHECK_EQ(mods[0].conflicts[0], std::string("lgnc"));
    CHECK_EQ(mods[0].conflicts[1], std::string("legacy-group"));
}

static void test_selection_never_forces_rejected_ndl() {
    using namespace xs::webos;
    const std::string ini =
        "[ndl-webos4]\n"
        "video = true\n"
        "audio = true\n"
        "weight = 100\n"
        "os_version = =4\n"
        "[lgnc]\n"
        "video = true\n"
        "audio = true\n"
        "weight = 80\n"
        "os_version = >=3.5.0,<5\n"
        "[pulse]\n"
        "audio = true\n"
        "weight = 50\n"
        "[dummy]\n"
        "video = true\n"
        "audio = true\n"
        "weight = 999\n";
    auto mods = parse_module_list(ini);

    // webOS 4 k5lp/k3lp: ndl-webos4 fails both checks; lgnc video ok, lgnc audio fails -> pulse.
    auto picked = select_output_modules(mods, {4, 10, 0}, [](const std::string &id, bool for_video) {
        if (id == "ndl-webos4") return false;
        if (id == "lgnc") return for_video;
        if (id == "pulse") return !for_video;
        return false;
    });
    CHECK_EQ(picked.first, std::string("lgnc"));
    CHECK_EQ(picked.second, std::string("pulse"));

    // No video module passes: must return {"", ""}, never force ndl-webos4!
    auto none = select_output_modules(mods, {4, 10, 0}, [](const std::string &, bool) { return false; });
    CHECK(none.first.empty());
    CHECK(none.second.empty());

    // Video passes, no audio passes: must return {video, ""}, never force video for audio!
    auto video_only = select_output_modules(mods, {4, 10, 0}, [](const std::string &id, bool for_video) {
        return for_video && id == "ndl-webos4";
    });
    CHECK_EQ(video_only.first, std::string("ndl-webos4"));
    CHECK(video_only.second.empty());

    // Conflict prevents pairing audio module that conflicts with selected video module.
    const std::string conflict_ini =
        "[vid]\nvideo = true\nweight = 100\nconflicts = bad-audio\n"
        "[bad-audio]\naudio = true\nweight = 90\n"
        "[good-audio]\naudio = true\nweight = 10\n";
    auto conflict_picked =
        select_output_modules(parse_module_list(conflict_ini), {5, 0, 0},
                              [](const std::string &, bool) { return true; });
    CHECK_EQ(conflict_picked.first, std::string("vid"));
    CHECK_EQ(conflict_picked.second, std::string("good-audio"));
}

static void test_backend_guards() {
    using namespace xs::webos;
    CHECK(is_ndl_module_name("ndl-webos4"));
    CHECK(is_ndl_module_name("ndl-webos5"));
    CHECK(!is_ndl_module_name("pulse"));
    CHECK(!is_ndl_module_name("lgnc"));
    CHECK(!is_ndl_module_name(nullptr));
    CHECK_EQ(video_area_backend_for_module("ndl-webos5"), VideoAreaBackend::Ndl);
    CHECK_EQ(video_area_backend_for_module("lgnc"), VideoAreaBackend::Lgnc);
    CHECK_EQ(video_area_backend_for_module("pulse"), VideoAreaBackend::None);
    CHECK_EQ(video_area_backend_for_module(nullptr), VideoAreaBackend::None);
}

int main() {
    test_version_matching();
    test_ini_parsing_and_malformed_lines();
    test_selection_never_forces_rejected_ndl();
    test_backend_guards();
    std::printf("webos_output_modules: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
