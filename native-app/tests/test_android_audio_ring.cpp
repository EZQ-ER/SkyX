// Host tests for Android AAudio SPSC ring buffer, real-time callback engine, burst latency
// tuner, and bounded disconnect recovery policy (zero Android/NDK/SDL2 deps).
#include <cstdio>
#include <vector>

#include "android/adapters/android_audio_ring.hpp"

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

static void test_spsc_ring_wraparound_and_trim() {
    using xs::android::SpscAudioRing;
    SpscAudioRing ring;
    ring.reset(SpscAudioRing::kRingCapacityFrames - 16u);
    CHECK_EQ(ring.producer_available(), uint32_t{0});
    CHECK_EQ(ring.producer_free(), SpscAudioRing::kRingCapacityFrames);

    std::vector<int16_t> in(64 * 2);
    for (int i = 0; i < 64; ++i) {
        in[i * 2] = static_cast<int16_t>(100 + i);
        in[i * 2 + 1] = static_cast<int16_t>(-100 - i);
    }
    CHECK_EQ(ring.push(in.data(), 64), uint32_t{64});
    CHECK_EQ(ring.consumer_available(), uint32_t{64});

    ring.request_trim_to(20);
    CHECK_EQ(ring.consume_trim_request(), uint32_t{44});
    CHECK_EQ(ring.consumer_available(), uint32_t{20});

    std::vector<int16_t> out(20 * 2, 0);
    CHECK_EQ(ring.pop(out.data(), 20), uint32_t{20});
    CHECK_EQ(out[0], static_cast<int16_t>(144));
    CHECK_EQ(out[1], static_cast<int16_t>(-144));
    CHECK_EQ(out[38], static_cast<int16_t>(163));
    CHECK_EQ(out[39], static_cast<int16_t>(-163));
}

static void test_callback_engine_prefill_underrun_and_drift() {
    using xs::android::AudioCallbackEngine;
    AudioCallbackEngine engine;
    std::vector<int16_t> pcm(480 * 2, 12000);  // 10 ms at 48 kHz
    std::vector<int16_t> out(480 * 2, -1);

    // Before prefill threshold (40 ms = 1920 frames), callback outputs silence.
    auto r0 = engine.push_pcm(pcm.data(), 480, 40);
    CHECK(!r0.prefill_ready);
    engine.render_callback(out.data(), 480);
    CHECK_EQ(out[0], int16_t{0});
    CHECK_EQ(engine.underrun_count(), uint32_t{0});

    // Push enough to satisfy prefill (40 ms).
    for (int i = 0; i < 3; ++i) engine.push_pcm(pcm.data(), 480, 40);
    CHECK(engine.prefill_ready());

    // Consume all frames and trigger one underrun fade-out.
    for (int i = 0; i < 4; ++i) engine.render_callback(out.data(), 480);
    CHECK_EQ(engine.underrun_count(), uint32_t{0});
    engine.render_callback(out.data(), 480);
    CHECK_EQ(engine.underrun_count(), uint32_t{1});
    // Fade-out must ramp to 0 smoothly without leaving a DC offset.
    CHECK_EQ(out.back(), int16_t{0});

    // Drift-shedding kicks in above target + 20 ms.
    engine.reset();
    for (int i = 0; i < 7; ++i) engine.push_pcm(pcm.data(), 480, 40);  // 70 ms
    auto shed = engine.push_pcm(pcm.data(), 480, 40);
    CHECK(shed.shed);
    CHECK(shed.frames_pushed < uint32_t{480});
}

static void test_burst_latency_tuner() {
    using xs::android::BurstLatencyTuner;
    BurstLatencyTuner tuner;
    // Initial buffer = 2 * burst (384), max = 4 * burst (768).
    CHECK_EQ(tuner.configure(192, 1024, 0, 1000), 384);
    CHECK_EQ(tuner.on_xrun_sample(0, 1100), 0);
    // First XRun bumps 384 -> 576.
    CHECK_EQ(tuner.on_xrun_sample(1, 1200), 576);
    // Cooldown (500 ms) blocks immediate second bump.
    CHECK_EQ(tuner.on_xrun_sample(2, 1400), 0);
    // After cooldown expires, second bump reaches max 768.
    CHECK_EQ(tuner.on_xrun_sample(2, 1800), 768);
    // Already at max buffer size -> no further bump.
    CHECK_EQ(tuner.on_xrun_sample(5, 3000), 0);
    // Tiny capacity clamps both initial and max.
    CHECK_EQ(tuner.configure(192, 300, 0, 0), 300);
    CHECK_EQ(tuner.max_buffer_frames(), 300);
}

static void test_recovery_policy() {
    using xs::android::AAudioRecoveryPolicy;
    AAudioRecoveryPolicy policy;
    CHECK(policy.can_attempt_open(0));
    CHECK(!policy.fallback_latched());

    // Failure 1 and 2 trigger 150 ms backoff.
    CHECK(policy.on_open_failure(1000));
    CHECK(!policy.can_attempt_open(1100));
    CHECK(policy.can_attempt_open(1150));
    CHECK(policy.on_disconnect(1200));
    CHECK(!policy.can_attempt_open(1300));
    CHECK(policy.can_attempt_open(1350));

    // Stable playback resets consecutive failure counter.
    policy.on_open_success(1400);
    policy.on_stable_playback(1400 + AAudioRecoveryPolicy::kStableResetMs);
    CHECK_EQ(policy.consecutive_failures(), 0);

    // 3 consecutive failures permanently latch SDL2 fallback.
    CHECK(policy.on_open_failure(5000));
    CHECK(policy.on_open_failure(5200));
    CHECK(!policy.on_open_failure(5400));
    CHECK(policy.fallback_latched());
    CHECK(!policy.can_attempt_open(99999));

    // Background close preserves permanent fallback latch.
    policy.on_background_close();
    CHECK(policy.fallback_latched());
    CHECK(!policy.can_attempt_open(99999));
}

int main() {
    test_spsc_ring_wraparound_and_trim();
    test_callback_engine_prefill_underrun_and_drift();
    test_burst_latency_tuner();
    test_recovery_policy();
    std::printf("android_audio_ring: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
