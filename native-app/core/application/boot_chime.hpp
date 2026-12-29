// Pure C++17 procedural startup sound synthesizer: Final C ("Cloud Sax + Spark Dissolve").
// Header-only with standard math/container headers only so core boundaries stay clean.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace xs::application {

constexpr int kBootChimeSampleRate = 48000;
constexpr int kBootChimeChannels = 2;
constexpr double kBootChimeDurationSec = 5.00;
constexpr size_t kBootChimeFrames = 240000;  // 48000 * 5.00

namespace boot_chime_detail {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline double midi_to_hz(double midi) {
    return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0);
}

inline void add_pan(double sample, double pan, double &out_l, double &out_r) {
    const double clamped = std::clamp(pan, -1.0, 1.0);
    const double angle = (clamped + 1.0) * (kPi * 0.25);
    out_l += sample * std::cos(angle);
    out_r += sample * std::sin(angle);
}

struct CombFilter {
    std::vector<float> buf;
    size_t idx = 0;
    float store = 0.0f;
    float decay = 0.83f;
    float damp = 0.36f;

    CombFilter(size_t delay_len, float dec, float dmp)
        : buf(delay_len, 0.0f), decay(dec), damp(dmp) {}

    float process(float in) {
        const float out = buf[idx];
        store = out * (1.0f - damp) + store * damp;
        buf[idx] = in + store * decay;
        if (++idx >= buf.size()) idx = 0;
        return out;
    }
};

struct AllPassFilter {
    std::vector<float> buf;
    size_t idx = 0;
    float gain = 0.45f;

    AllPassFilter(size_t delay_len, float g) : buf(delay_len, 0.0f), gain(g) {}

    float process(float in) {
        const float delayed = buf[idx];
        const float out = delayed - in * gain;
        buf[idx] = in + delayed * gain;
        if (++idx >= buf.size()) idx = 0;
        return out;
    }
};

struct BiquadLowPass {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    void set(double sr, double cutoff_hz, double q) {
        const double fc = std::clamp(cutoff_hz, 40.0, sr * 0.45);
        const double w0 = kTwoPi * fc / sr;
        const double cos_w = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 - cos_w) * 0.5) / a0;
        b1 = (1.0 - cos_w) / a0;
        b2 = b0;
        a1 = (-2.0 * cos_w) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    double process(double x) {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

inline void render_kick(std::vector<double> &buf_l, std::vector<double> &buf_r,
                        double start_s, double amp, double punch_hz, double body_hz) {
    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>(0.34 * sr);
    double phase = 0.0;
    double tap_phase = 0.0;
    for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
        const double t = static_cast<double>(k) / sr;
        const double freq = body_hz + (punch_hz - body_hz) * std::exp(-t / 0.036);
        phase += kTwoPi * freq / sr;
        const double env = std::min(1.0, t / 0.002) * std::exp(-t / 0.135);
        const double body = std::tanh(1.26 * std::sin(phase)) * env;
        tap_phase += kTwoPi * 1150.0 / sr;
        const double tap = (t < 0.008) ? (std::sin(tap_phase) * std::exp(-t / 0.004) * 0.085) : 0.0;
        const double s = (body + tap) * amp;
        add_pan(s, 0.0, buf_l[i0 + k], buf_r[i0 + k]);
    }
}

inline void render_rim(std::vector<double> &buf_l, std::vector<double> &buf_r,
                       double start_s, double amp, double pan) {
    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>(0.035 * sr);
    double p1 = 0.0;
    double p2 = 0.0;
    for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
        const double t = static_cast<double>(k) / sr;
        const double f1 = 1650.0 + 750.0 * std::exp(-t / 0.004);
        p1 += kTwoPi * f1 / sr;
        p2 += kTwoPi * 2950.0 / sr;
        const double env = std::min(1.0, t / 0.0005) * std::exp(-t / 0.0085);
        const double snap = (0.68 * std::sin(p1) + 0.32 * std::sin(p2)) * env * amp;
        add_pan(snap, pan, buf_l[i0 + k], buf_r[i0 + k]);
    }
}

inline void render_sub(std::vector<double> &buf_l, std::vector<double> &buf_r,
                       double start_s, double dur_s, double midi, double amp, double tau_s) {
    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>(dur_s * sr);
    const double freq = midi_to_hz(midi);
    double phase = 0.0;
    for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
        const double t = static_cast<double>(k) / sr;
        phase += kTwoPi * freq / sr;
        const double atk = std::min(1.0, t / 0.012);
        const double tail = (dur_s > 0.05 && t > dur_s - 0.05) ? ((dur_s - t) / 0.05) : 1.0;
        const double env = atk * std::max(0.0, tail) * std::exp(-t / tau_s);
        const double wave = std::sin(phase) + 0.14 * std::sin(2.0 * phase);
        const double s = std::tanh(1.18 * wave) * env * amp;
        add_pan(s, 0.0, buf_l[i0 + k], buf_r[i0 + k]);
    }
}

inline bool chime_cancelled(const std::function<bool()> &should_cancel) {
    return should_cancel && should_cancel();
}

inline void render_sax_note(std::vector<double> &buf_l, std::vector<double> &buf_r,
                            double start_s, double dur_s, double midi, double amp, double pan,
                            double release_s, double glide_from_midi, double glide_s,
                            const std::function<bool()> &should_cancel = {}) {
    static constexpr double kHarmonics[8] = {1.00, 0.58, 0.78, 0.30, 0.42, 0.16, 0.20, 0.08};
    static constexpr double kDetuneL[3] = {0.9964, 1.0000, 1.0024};
    static constexpr double kDetuneR[3] = {0.9976, 1.0000, 1.0036};

    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>((dur_s + release_s) * sr);
    double phase_l[3] = {0.0, 0.0, 0.0};
    double phase_r[3] = {0.0, 0.0, 0.0};
    BiquadLowPass filt_l;
    BiquadLowPass filt_r;

    const double angle = (std::clamp(pan, -1.0, 1.0) + 1.0) * (kPi * 0.25);
    const double gain_l = std::cos(angle);
    const double gain_r = std::sin(angle);
    const double norm_h = 2.65;

    for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
        if ((k & 255u) == 0u && chime_cancelled(should_cancel)) return;
        const double t = static_cast<double>(k) / sr;
        double cur_midi = midi;
        if (glide_s > 0.0 && t < glide_s) {
            const double u = t / glide_s;
            const double ease = 1.0 - (1.0 - u) * (1.0 - u);
            cur_midi = glide_from_midi + (midi - glide_from_midi) * ease;
        }
        // Subtle expressive pitch vibrato on the sustained final Bb4.
        if (dur_s > 0.8 && t > 0.18) {
            cur_midi += 0.06 * std::min(1.0, (t - 0.18) / 0.28) * std::sin(kTwoPi * 4.8 * t);
        }
        const double base_hz = midi_to_hz(cur_midi);

        double env = 1.0;
        if (t < 0.018) {
            env = t / 0.018;
        } else if (t > dur_s) {
            const double tr = t - dur_s;
            env = std::exp(-tr / std::max(0.05, release_s * 0.34));
        } else {
            env = 0.88 + 0.12 * std::exp(-(t - 0.018) / 0.085);
        }

        // Velvet 2-pole filter sweep: 340 -> 2150 -> 900 -> 420 Hz.
        double cutoff = 900.0;
        if (t < 0.045) {
            cutoff = 340.0 + (2150.0 - 340.0) * (t / 0.045);
        } else if (t < 0.24) {
            cutoff = 2150.0 + (900.0 - 2150.0) * ((t - 0.045) / 0.195);
        } else {
            const double tail_u = std::clamp((t - 0.24) / std::max(0.20, dur_s + release_s - 0.24), 0.0, 1.0);
            cutoff = 900.0 + (420.0 - 900.0) * tail_u;
        }

        double sum_l = 0.0;
        double sum_r = 0.0;
        for (int v = 0; v < 3; ++v) {
            phase_l[v] += kTwoPi * base_hz * kDetuneL[v] / sr;
            phase_r[v] += kTwoPi * base_hz * kDetuneR[v] / sr;
            if (phase_l[v] >= kTwoPi) phase_l[v] -= kTwoPi;
            if (phase_r[v] >= kTwoPi) phase_r[v] -= kTwoPi;
            // Chebyshev harmonic recurrence: exact sin(m*phase) with one sin/cos pair per voice.
            const double sl1 = std::sin(phase_l[v]);
            const double two_cl = 2.0 * std::cos(phase_l[v]);
            const double sr1 = std::sin(phase_r[v]);
            const double two_cr = 2.0 * std::cos(phase_r[v]);
            double sl_prev = 0.0, sl_cur = sl1;
            double sr_prev = 0.0, sr_cur = sr1;
            double vl = kHarmonics[0] * sl_cur;
            double vr = kHarmonics[0] * sr_cur;
            for (int h = 1; h < 8; ++h) {
                const double sl_next = two_cl * sl_cur - sl_prev;
                sl_prev = sl_cur;
                sl_cur = sl_next;
                vl += kHarmonics[h] * sl_cur;
                const double sr_next = two_cr * sr_cur - sr_prev;
                sr_prev = sr_cur;
                sr_cur = sr_next;
                vr += kHarmonics[h] * sr_cur;
            }
            sum_l += vl / norm_h;
            sum_r += vr / norm_h;
        }
        sum_l /= 3.0;
        sum_r /= 3.0;

        // Gentle tube saturation.
        sum_l = std::tanh(1.22 * sum_l * 0.55) / 0.55;
        sum_r = std::tanh(1.22 * sum_r * 0.55) / 0.55;

        if ((k & 7u) == 0u) {
            filt_l.set(sr, cutoff, 0.92);
            filt_r.set(sr, cutoff, 0.92);
        }
        const double out_l = filt_l.process(sum_l) * env * amp;
        const double out_r = filt_r.process(sum_r) * env * amp;
        buf_l[i0 + k] += out_l * gain_l;
        buf_r[i0 + k] += out_r * gain_r;
    }
}

inline void render_cloud_pad(std::vector<double> &buf_l, std::vector<double> &buf_r,
                             double start_s, double dur_s, double attack_s, double decay_s,
                             double amp) {
    static constexpr double kMidi[4] = {58.0, 65.0, 70.0, 74.0};  // Bb major
    static constexpr double kPan[4] = {-0.46, -0.46 + 0.92 / 3.0, -0.46 + 1.84 / 3.0, 0.46};
    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>(dur_s * sr);

    for (int v = 0; v < 4; ++v) {
        const double f1 = midi_to_hz(kMidi[v]) * 0.9985;
        const double f2 = midi_to_hz(kMidi[v]) * 1.0015;
        double p1 = 0.0;
        double p2 = 0.0;
        for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
            const double t = static_cast<double>(k) / sr;
            p1 += kTwoPi * f1 / sr;
            p2 += kTwoPi * f2 / sr;
            const double atk = std::min(1.0, t / attack_s);
            const double rel = std::exp(-std::max(0.0, t - attack_s) / decay_s);
            const double env = atk * atk * rel;
            const double wave = 0.5 * (std::sin(p1) + std::sin(p2)) + 0.16 * std::sin(p1 * 2.0);
            add_pan(wave * env * amp * 0.48, kPan[v], buf_l[i0 + k], buf_r[i0 + k]);
        }
    }
}

inline void render_sparkle(std::vector<double> &buf_l, std::vector<double> &buf_r,
                           double start_s, double dur_s, double midi, double amp,
                           double pan, double decay_s) {
    const double sr = static_cast<double>(kBootChimeSampleRate);
    const size_t n_total = buf_l.size();
    const size_t i0 = static_cast<size_t>(std::max(0.0, start_s * sr));
    const size_t len = static_cast<size_t>(dur_s * sr);
    const double freq = midi_to_hz(midi);
    double p1 = 0.0;
    double p2 = 0.0;
    double p3 = 0.0;
    for (size_t k = 0; k < len && i0 + k < n_total; ++k) {
        const double t = static_cast<double>(k) / sr;
        p1 += kTwoPi * freq / sr;
        p2 += kTwoPi * (freq * 2.0) / sr;
        p3 += kTwoPi * (freq * 3.0) / sr;
        const double atk = std::min(1.0, t / 0.008);
        const double env = atk * std::exp(-t / decay_s);
        const double bell = std::sin(p1)
                          + 0.34 * std::sin(p2) * std::exp(-t / (decay_s * 0.52))
                          + 0.12 * std::sin(p3) * std::exp(-t / (decay_s * 0.28));
        add_pan(bell * env * amp, pan, buf_l[i0 + k], buf_r[i0 + k]);
    }
}

}  // namespace boot_chime_detail

inline std::vector<int16_t> synthesize_boot_chime_pcm(
    const std::function<bool()> &should_cancel = {}) {
    using namespace boot_chime_detail;
    const double sr = static_cast<double>(kBootChimeSampleRate);
    static constexpr double kNotes[5][2] = {{196.0, 0.2}, {293.66, 0.6}, {392.0, 1.0}, {587.33, 2.35}, {783.99, 2.4}};
    std::vector<int16_t> pcm(kBootChimeFrames * static_cast<size_t>(kBootChimeChannels), 0);
    uint32_t seed = 7u;
    double noise = 0.0;
    for (size_t i = 0; i < kBootChimeFrames; ++i) {
        if ((i & 1023u) == 0u && chime_cancelled(should_cancel)) return {};
        const double t = static_cast<double>(i) / sr;
        double s = 0.0;
        for (const auto &n : kNotes) {
            const double u = t - n[1];
            if (u > 0.0) s += std::sin(kTwoPi * n[0] * u) * (1.0 - std::exp(-u * 30.0)) * std::exp(-u * 1.3);
        }
        seed = seed * 1664525u + 1013904223u;
        noise += 0.15 * (static_cast<double>(seed >> 16) / 32768.0 - 1.0 - noise);
        const double w = std::sin(kPi * std::clamp(t - 1.85, 0.0, 0.5) / 0.5);
        s += noise * w * w * 1.5;
        s *= std::clamp((5.0 - t) / 0.6, 0.0, 1.0);
        const auto v = static_cast<int16_t>(std::lround(std::clamp(s * 0.22, -1.0, 1.0) * 32767.0));
        pcm[i * 2] = v;
        pcm[i * 2 + 1] = v;
    }
    return pcm;
}

}  // namespace xs::application
