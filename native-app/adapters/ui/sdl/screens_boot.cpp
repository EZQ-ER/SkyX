// Boot intro screen.
#include "adapters/ui/sdl/boot_anim.hpp"
#include "adapters/ui/sdl/boot_intro.hpp"
#include "adapters/ui/sdl/screens_internal.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace xs::screens {

using namespace ui;
using namespace ui::tok;

void boot_intro(Ui &ui, double elapsed_s, bool preview) {
    (void)preview;
    boot_anim::draw(ui.renderer(), ui.boot_art(), static_cast<float>(elapsed_s));
}

}  // namespace xs::screens
