// Project Kestrell easter egg: the original SkyX logo assembles with a burst of pixel sparks.
#include "kestrell/kestrell_egg.hpp"

#include "adapters/ui/sdl/boot_anim.hpp"
#include "adapters/ui/sdl/tokens.hpp"
#include "core/application/settings.hpp"
#include "kestrell/kestrell_build.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace xs::screens {

using namespace ui;

void kestrell_egg(Ui &ui, float t) {
    SDL_Renderer *r = ui.renderer();
    SDL_Texture *const *tex = ui.boot_art();
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const auto span = [t](float from, float len) { return std::clamp((t - from) / len, 0.0f, 1.0f); };
    // Ease-out with a small overshoot.
    const auto pop = [](float x) {
        const float u = x - 1.0f;
        return 1.0f + 2.7f * u * u * u + 1.7f * u * u;
    };
    const auto draw = [&](int n, float x, float y, float w, float h, float alpha) {
        if (!tex[n] || alpha <= 0.0f) return;
        SDL_SetTextureAlphaMod(tex[n], static_cast<Uint8>(std::min(alpha, 1.0f) * 255.0f));
        const SDL_FRect dst{x, y, w, h};
        SDL_RenderCopyF(r, tex[n], nullptr, &dst);
        SDL_SetTextureAlphaMod(tex[n], 255);
    };

    boot_anim::rect(r, 0, 0, 1920, 1080, 0, 0, 0, span(0.0f, 0.3f));

    const float bob = std::sin(std::max(0.0f, t - 2.6f) * 1.8f) * 6.0f;
    const float cx = 960.0f, cy = 390.0f;

    // Shockwave rings and sparks fire as the X lands.
    const float hit = t - 1.15f;
    if (hit > 0.0f) {
        for (int ring = 0; ring < 2; ring++) {
            const float k = std::clamp((hit - ring * 0.18f) / 1.1f, 0.0f, 1.0f);
            if (k <= 0.0f || k >= 1.0f) continue;
            const float radius = 120.0f + boot_anim::ease(k) * 820.0f;
            for (int i = 0; i < 120; i++) {
                const float a = i * 6.2831853f / 120.0f;
                boot_anim::rect(r, cx + std::cos(a) * radius, cy + std::sin(a) * radius, 6, 6, 124, 242, 90,
                                (1.0f - k) * 0.8f);
            }
        }
        for (unsigned i = 0; i < 90; i++) {
            const unsigned h = (i + 1) * 2654435761u;
            const float a = static_cast<float>(h % 628) / 100.0f;
            const float speed = 260.0f + static_cast<float>((h >> 10) % 620);
            const float travel = (1.0f - std::exp(-hit * 2.2f)) / 2.2f * speed;
            const float size = 5.0f + static_cast<float>((h >> 20) % 8);
            // Each spark fades into a slow twinkle that stays on screen.
            const float twinkle = 0.18f + 0.14f * std::sin(t * 3.0f + static_cast<float>(i));
            const float alpha = std::max(1.0f - hit / 1.4f, twinkle);
            boot_anim::rect(r, cx + std::cos(a) * travel * 1.5f, cy + std::sin(a) * travel + hit * 6.0f, size,
                            size, 124, 242, 90, alpha);
        }
    }

    // Original logo layers: cloud, slashed X, wordmark.
    const float cloud = span(0.2f, 0.7f);
    if (cloud > 0.0f) {
        const float s = 0.4f + 0.6f * pop(cloud);
        draw(0, cx - 283.0f * s, 390.0f - 189.0f * s + bob, 566.0f * s, 377.0f * s, cloud * 2.0f);
    }
    const float slash = span(0.75f, 0.4f);
    if (slash > 0.0f) {
        const float off = (1.0f - slash * slash) * 700.0f;  // flies in along its own diagonal
        for (int trail = 3; trail >= 0; trail--) {
            const float o = off + trail * 45.0f * (1.0f - slash);
            if (trail > 0 && slash >= 1.0f) continue;
            draw(1, 789.0f + o * 0.75f, 226.0f - o + bob, 383.0f, 351.0f, trail ? 0.18f : 1.0f);
        }
    }
    const float word = span(1.35f, 0.6f);
    draw(2, 643.0f, 626.0f + (1.0f - boot_anim::ease(word)) * 60.0f, 633.0f, 133.0f, word);

    // "2.0.0 Kestrell" types itself in.
    const std::string label = std::string(kAppVersion) + " " + kestrell::kCodename;
    const int shown = std::clamp(static_cast<int>((t - 1.9f) * 16.0f), 0, static_cast<int>(label.size()));
    if (shown > 0) {
        const int size = 56, tracking = 6;
        const int x = 960 - ui.measure_raw(label, size, Weight::Regular, tracking) / 2;
        ui.text_raw(label.substr(0, static_cast<size_t>(shown)), x, 800, size, Color{255, 255, 255, 255},
                    Weight::Regular, Align::Left, tracking);
    }

    // White flash on impact.
    if (hit > 0.0f && hit < 0.25f) boot_anim::rect(r, 0, 0, 1920, 1080, 255, 255, 255, (0.25f - hit));
}

}  // namespace xs::screens
