#include "games/tron/tron_audio.h"

#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>

#define SAMPLE_RATE         44100
#define CONTROL_BLOCK_SIZE  64
#define WAVETABLE_SIZE      1024
#define WAVETABLE_MASK      (WAVETABLE_SIZE - 1)
#define TWO_PI              6.28318530718f

/* Motor tuning constants */
#define PITCH_START_HZ      92.4f
#define PITCH_TOP_HZ        116.0f
#define VIBRATO_HZ          0.45f
#define VIBRATO_DEPTH       0.006f
#define HARMONIC_3RD        0.85f
#define HARMONIC_5TH        0.17f
#define NOISE_MIX           0.025f
#define MASTER_GAIN         0.75f

/* Envelope & gameplay timings */
#define START_DELAY_SEC     2.12f
#define TURN_DIP_SEC        0.12f
#define TURBO_BOOST_RATIO   0.20f
#define TURBO_RAMP_SEC      0.12f

typedef struct {
    float time;
    float hz;
} PitchPoint;

static const PitchPoint g_pitch_curve[] = {
    {0.0f,  92.4f}, {0.5f,  95.7f}, {1.0f,  99.4f}, {1.5f, 103.2f},
    {2.0f, 106.4f}, {2.5f, 107.8f}, {3.0f, 108.4f}, {3.5f, 109.2f},
    {4.0f, 110.5f}, {4.5f, 111.2f}, {5.5f, 112.7f}, {6.5f, 114.3f},
    {7.5f, 116.0f}
};

static float g_motor_wave[WAVETABLE_SIZE];
static bool  g_wave_ready = false;

static void tron_build_wavetable(void) {
    if (g_wave_ready)
        return;

    for (int i = 0; i < WAVETABLE_SIZE; i++) {
        float cycle_position = (float)i / WAVETABLE_SIZE;
        float angle = TWO_PI * cycle_position;

        float fundamental = sinf(angle);
        float third_harmonic = sinf(3.0f * angle);
        float fifth_harmonic = sinf(5.0f * angle);

        g_motor_wave[i] =
            fundamental +
            HARMONIC_3RD * third_harmonic +
            HARMONIC_5TH * fifth_harmonic;
    }

    g_wave_ready = true;
}

static float tron_eval_pitch_curve(float elapsed) {
    const size_t count = sizeof(g_pitch_curve) / sizeof(g_pitch_curve[0]);

    if (elapsed <= 0.0f)
        return PITCH_START_HZ;
    if (elapsed >= g_pitch_curve[count - 1].time)
        return PITCH_TOP_HZ;

    for (size_t i = 0; i + 1 < count; i++) {
        const PitchPoint a = g_pitch_curve[i];
        const PitchPoint b = g_pitch_curve[i + 1];

        if (elapsed <= b.time) {
            float t = (elapsed - a.time) / (b.time - a.time);
            return a.hz + (b.hz - a.hz) * t;
        }
    }

    return PITCH_TOP_HZ;
}

static inline float tron_next_noise(TronAudio *audio) {
    uint32_t x = audio->noise_state ? audio->noise_state : 0x6d2b79f5U;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    audio->noise_state = x;
    return (float)(x >> 8) * (1.0f / 8388607.5f) - 1.0f;
}

static inline float tron_clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

/* Advances motor state by `dt` seconds and returns the instantaneous frequency */
static float tron_step_pitch(TronAudio *audio, float dt, float turbo_target) {
    if (!audio->motor_enabled) {
        audio->start_elapsed += dt;
        if (audio->start_elapsed < START_DELAY_SEC)
            return 0.0f;

        audio->motor_enabled = true;
        audio->frequency = PITCH_START_HZ;
        audio->elapsed = 0.0f;
    }

    /* Smooth turbo ramp */
    float turbo_step = dt / TURBO_RAMP_SEC;
    if (audio->turbo_amount < turbo_target)
        audio->turbo_amount = fminf(audio->turbo_amount + turbo_step, turbo_target);
    else if (audio->turbo_amount > turbo_target)
        audio->turbo_amount = fmaxf(audio->turbo_amount - turbo_step, turbo_target);

    /* Turn dip recovery vs. normal acceleration curve */
    if (audio->dipping) {
        audio->dip_elapsed += dt;
        float t = audio->dip_elapsed / TURN_DIP_SEC;

        if (t >= 1.0f) {
            audio->dipping = false;
            audio->elapsed = 0.0f;
            audio->frequency = PITCH_START_HZ;
        } else {
            float eased = t * t * (3.0f - 2.0f * t); /* Smoothstep */
            audio->frequency = audio->dip_start_frequency +
                (PITCH_START_HZ - audio->dip_start_frequency) * eased;
        }
    } else {
        audio->elapsed += dt;
        audio->frequency = tron_eval_pitch_curve(audio->elapsed);
    }

    float vibrato = 1.0f + VIBRATO_DEPTH * sinf(TWO_PI * VIBRATO_HZ * audio->elapsed);
    float turbo   = 1.0f + TURBO_BOOST_RATIO * audio->turbo_amount;
    return audio->frequency * turbo * vibrato;
}

static void tron_handle_requests(TronAudio *audio) {
    if (atomic_exchange_explicit(&audio->start_sequence_requested, false, memory_order_acq_rel)) {
        audio->turbo_amount = 0.0f;
        audio->phase         = 0.0f;
        audio->frequency     = PITCH_START_HZ;
        audio->elapsed       = 0.0f;
        audio->start_elapsed = 0.0f;
        audio->dipping       = false;
        audio->motor_enabled = false;
        atomic_store_explicit(&audio->turn_requested, false, memory_order_release);
    }

    if (atomic_exchange_explicit(&audio->turn_requested, false, memory_order_acq_rel)) {
        if (audio->motor_enabled) {
            audio->dip_start_frequency = audio->frequency;
            audio->dip_elapsed         = 0.0f;
            audio->elapsed             = 0.0f;
            audio->dipping             = true;
        }
    }
}

static int16_t tron_generate_sample(TronAudio *audio) {
    unsigned int idx = (unsigned int)(audio->phase * (float)WAVETABLE_SIZE) & WAVETABLE_MASK;
    float sample = MASTER_GAIN * g_motor_wave[idx] + NOISE_MIX * tron_next_noise(audio);

    return (int16_t)(tron_clampf(sample, -1.0f, 1.0f) * (float)INT16_MAX);
}

static void tron_bike_audio_processor(void *user_data, void *buffer, unsigned int frames) {
    TronAudio *audio = user_data;
    if (audio == NULL || buffer == NULL || frames == 0)
        return;

    int16_t *out = buffer;

    if (!atomic_load_explicit(&audio->active, memory_order_acquire)) {
        memset(out, 0, frames * sizeof(int16_t));
        return;
    }

    tron_handle_requests(audio);

    const float sample_dt    = 1.0f / (float)SAMPLE_RATE;
    const float turbo_target = atomic_load_explicit(&audio->turbo_requested, memory_order_acquire) ? 1.0f : 0.0f;

    unsigned int pos = 0;
    while (pos < frames) {
        unsigned int chunk = frames - pos;
        if (chunk > CONTROL_BLOCK_SIZE)
            chunk = CONTROL_BLOCK_SIZE;

        float hz = tron_step_pitch(audio, sample_dt * (float)chunk, turbo_target);

        if (hz <= 0.0f) {
            memset(&out[pos], 0, chunk * sizeof(int16_t));
            pos += chunk;
            continue;
        }

        float phase_step = hz * sample_dt;

        for (unsigned int i = 0; i < chunk; i++) {
            audio->phase += phase_step;
            if (audio->phase >= 1.0f)
                audio->phase -= 1.0f;

            out[pos + i] = tron_generate_sample(audio);
        }

        pos += chunk;
    }
}

bool tron_audio_init(TronAudio *audio, AudioManager *manager, ResourceGroupHandle group) {
    if (audio == NULL || manager == NULL)
        return false;

    tron_build_wavetable();

    *audio = (TronAudio){0};
    audio->stream      = AUDIO_STREAM_HANDLE_INVALID;
    audio->frequency   = PITCH_START_HZ;
    audio->noise_state = 0x6d2b79f5U;

    atomic_init(&audio->active, false);
    atomic_init(&audio->start_sequence_requested, false);
    atomic_init(&audio->turn_requested, false);
    atomic_init(&audio->turbo_requested, false);

    AudioStreamData stream_data = {
        .sample_rate = SAMPLE_RATE,
        .sample_size = 16,
        .channels    = 1,
        .processor   = tron_bike_audio_processor,
        .user_data   = audio
    };

    AudioStreamCreateResult result = audio_manager_create_stream(manager, group, stream_data);
    if (result.error != AUDIO_ERROR_NONE)
        return false;

    audio->stream = result.handle;
    return audio_manager_play_stream(manager, audio->stream);
}

void tron_audio_set_active(TronAudio *audio, bool active) {
    if (audio != NULL)
        atomic_store_explicit(&audio->active, active, memory_order_release);
}

void tron_audio_start_sequence(TronAudio *audio) {
    if (audio != NULL) {
        atomic_store_explicit(&audio->turbo_requested, false, memory_order_release);
        atomic_store_explicit(&audio->start_sequence_requested, true, memory_order_release);
    }
}

void tron_audio_request_turn(TronAudio *audio) {
    if (audio != NULL)
        atomic_store_explicit(&audio->turn_requested, true, memory_order_release);
}

void tron_audio_set_turbo(TronAudio *audio, bool enabled) {
    if (audio != NULL)
        atomic_store_explicit(&audio->turbo_requested, enabled, memory_order_release);
}
