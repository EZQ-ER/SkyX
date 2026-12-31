// Project Kestrell: build identity for SkyX 2.0.0.
#pragma once

namespace xs::kestrell {
inline constexpr const char *kCodename = "Kestrell";
inline constexpr const char *kBuild = "2.0.0.31.12.26";  // version.day.month.year
inline constexpr int kEggPresses = 10;
inline constexpr int kEggPressGapMs = 2000;   // a longer pause restarts the count
inline constexpr int kEggCloseGuardMs = 1200;  // ignore leftover presses right after it opens
}  // namespace xs::kestrell
