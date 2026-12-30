// The cloud session left running on the service, remembered across app restarts.
#pragma once
#include <cstdint>
#include <sstream>
#include <string>

namespace xs {
inline constexpr const char *kSessionRecordKey = "active_session.txt";
// How long after the app last saw a session we still assume the service holds it.
inline constexpr int64_t kSessionResumeGraceS = 10 * 60;

struct SessionRecord {
    std::string game_id;
    int64_t started_s = 0;  // wall clock, first connect
    int64_t seen_s = 0;     // wall clock, last time the app was connected

    bool resumable(const std::string &id, int64_t now_s) const {
        return !id.empty() && id == game_id && now_s >= seen_s && now_s - seen_s < kSessionResumeGraceS;
    }
    std::string serialize() const {
        return game_id + "\n" + std::to_string(started_s) + "\n" + std::to_string(seen_s) + "\n";
    }
    static SessionRecord parse(const std::string &text) {
        SessionRecord r;
        std::istringstream in(text);
        if (!std::getline(in, r.game_id) || !(in >> r.started_s >> r.seen_s)) return {};
        return r;
    }
};
}  // namespace xs
