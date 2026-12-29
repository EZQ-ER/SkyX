// Controller diagram for the Custom remote mapping screen: a 1920x1080 PNG of the artwork.
#pragma once

#include <cstddef>
#include <cstdint>

namespace xs::ui {

const std::uint8_t *controller_art_png() noexcept;
std::size_t controller_art_png_size() noexcept;

}  // namespace xs::ui
