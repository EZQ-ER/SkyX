#pragma once

#include "adapters/ui/sdl/ui.hpp"

namespace xs::screens {
// Full-screen easter egg on the 1920x1080 canvas; `t` is seconds since it opened.
void kestrell_egg(ui::Ui &ui, float t);
}  // namespace xs::screens
