// GLES2 Clarity / Contrast-Adaptive Sharpening shader for crisp 1080p -> 4K TV upscaling.
// Exclusive SkyX feature toggled from the In-Stream Guide (Quick Menu).
// Pure header: GLSL ES 2.0 sources and state/policy helpers compile on every platform
// (host, webOS, Tizen, Android) with zero mandatory GLES2 header dependencies.
#pragma once

#include <algorithm>
#include <cstdint>

namespace xs::ui {

inline constexpr const char *kClarityVertexShader = R"glsl(
attribute vec2 a_position;
attribute vec2 a_texcoord;
varying vec2 v_texcoord;

void main() {
    gl_Position = vec4(a_position, 0.0, 1.0);
    v_texcoord = a_texcoord;
}
)glsl";

// Lightweight 5-tap Contrast-Adaptive Sharpening (CAS-inspired) fragment shader for GLES2.
// Enhances micro-contrast on upscaled 1080p frames without ringing or amplifying flat noise.
inline constexpr const char *kClarityFragmentShader = R"glsl(
precision mediump float;
uniform sampler2D u_texture;
uniform vec2 u_texel_size;
uniform float u_strength;
varying vec2 v_texcoord;

void main() {
    vec3 c = texture2D(u_texture, v_texcoord).rgb;
    if (u_strength <= 0.001) {
        gl_FragColor = vec4(c, 1.0);
        return;
    }

    vec3 n = texture2D(u_texture, v_texcoord + vec2(0.0, -u_texel_size.y)).rgb;
    vec3 s = texture2D(u_texture, v_texcoord + vec2(0.0,  u_texel_size.y)).rgb;
    vec3 w = texture2D(u_texture, v_texcoord + vec2(-u_texel_size.x, 0.0)).rgb;
    vec3 e = texture2D(u_texture, v_texcoord + vec2( u_texel_size.x, 0.0)).rgb;

    // Local min/max envelope keeps sharpened pixels bounded (anti-ringing).
    vec3 mn = min(min(min(n, s), min(w, e)), c);
    vec3 mx = max(max(max(n, s), max(w, e)), c);

    // High-pass detail from the 4 cardinal neighbors.
    vec3 blur = 0.25 * (n + s + w + e);
    vec3 detail = c - blur;

    // Attenuate sharpening near extreme contrast edges to prevent bright halos.
    vec3 amp = clamp(min(mn, 1.0 - mx) / max(mx, vec3(0.001)), 0.0, 1.0);
    vec3 sharpened = clamp(c + detail * (u_strength * (0.45 + 0.55 * amp)), mn, mx);
    gl_FragColor = vec4(sharpened, 1.0);
}
)glsl";

struct ClarityShaderConfig {
    bool enabled = false;
    float strength = 0.55f;   // Default tuned for 1080p -> 4K viewing distance
    int source_width = 1920;
    int source_height = 1080;
    int output_width = 3840;
    int output_height = 2160;
};

// Computes effective sharpening weight (0.0 when disabled or not upscaling).
inline float clarity_strength_for_resolution(const ClarityShaderConfig &cfg) {
    if (!cfg.enabled) return 0.0f;
    const float clamped = std::clamp(cfg.strength, 0.0f, 1.5f);
    if (cfg.source_width <= 0 || cfg.source_height <= 0 || cfg.output_width <= 0 || cfg.output_height <= 0)
        return clamped;
    // Stronger micro-contrast boost when upscaling (e.g. 1080p -> 4K or 720p -> 1080p/4K);
    // gentle clarity pass when native resolution matches output.
    const bool upscaling = cfg.output_width > cfg.source_width || cfg.output_height > cfg.source_height;
    return upscaling ? clamped : clamped * 0.45f;
}

inline void clarity_texel_size(int source_width, int source_height, float &dx, float &dy) {
    dx = source_width > 0 ? 1.0f / static_cast<float>(source_width) : 1.0f / 1920.0f;
    dy = source_height > 0 ? 1.0f / static_cast<float>(source_height) : 1.0f / 1080.0f;
}

class ClarityShader {
public:
    void set_enabled(bool enabled) { cfg_.enabled = enabled; }
    bool enabled() const { return cfg_.enabled; }

    void set_strength(float strength) { cfg_.strength = std::clamp(strength, 0.0f, 1.5f); }
    float strength() const { return cfg_.strength; }

    void set_dimensions(int src_w, int src_h, int out_w, int out_h) {
        cfg_.source_width = src_w;
        cfg_.source_height = src_h;
        cfg_.output_width = out_w;
        cfg_.output_height = out_h;
    }

    float effective_strength() const { return clarity_strength_for_resolution(cfg_); }
    bool should_apply() const { return effective_strength() > 0.001f; }

    static constexpr const char *vertex_source() { return kClarityVertexShader; }
    static constexpr const char *fragment_source() { return kClarityFragmentShader; }

private:
    ClarityShaderConfig cfg_{};
};

}  // namespace xs::ui
