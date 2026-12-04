#include "games/tron/tron_audio.h"

#include <stddef.h>
#include <math.h>
#include <limits.h>

#define TRON_BIKE_SAMPLE_RATE 44100
#define TRON_BIKE_START_HZ 92.4f
#define TRON_BIKE_TOP_HZ 116.0f
#define TRON_BIKE_VIBRATO_HZ 0.45f
#define TRON_BIKE_VIBRATO_DEPTH 0.006f
#define TRON_BIKE_THIRD_HARMONIC 0.85f
#define TRON_BIKE_FIFTH_HARMONIC 0.17f
#define TRON_BIKE_NOISE_LEVEL 0.025f
#define TRON_BIKE_LEVEL 0.75f
#define TRON_BIKE_DIP_SECONDS 0.24f
#define TRON_BIKE_TURBO_PITCH_BOOST 0.20f
#define TRON_BIKE_TURBO_RAMP_SECONDS 0.12f
#define TRON_START_CUE_SECONDS 2.12f
#define TRON_TWO_PI 6.28318530718f

typedef struct {
    float seconds;
    float frequency;
} TronBikePitchPoint;

static const TronBikePitchPoint g_tron_bike_pitch_curve[] = {
    {0.0f, 92.4f},
    {0.5f, 95.7f},
    {1.0f, 99.4f},
    {1.5f, 103.2f},
    {2.0f, 106.4f},
    {2.5f, 107.8f},
    {3.0f, 108.4f},
    {3.5f, 109.2f},
    {4.0f, 110.5f},
    {4.5f, 111.2f},
    {5.5f, 112.7f},
    {6.5f, 114.3f},
    {7.5f, 116.0f}
};

static float tron_bike_pitch_at(float seconds) {
    const unsigned int point_count =
        sizeof(g_tron_bike_pitch_curve) / sizeof(g_tron_bike_pitch_curve[0]);

    if (seconds >= g_tron_bike_pitch_curve[point_count - 1].seconds)
        return TRON_BIKE_TOP_HZ;

    for (unsigned int i = 0; i + 1 < point_count; i++) {
        const TronBikePitchPoint *start = &g_tron_bike_pitch_curve[i];
        const TronBikePitchPoint *end = &g_tron_bike_pitch_curve[i + 1];

        if (seconds > end->seconds)
            continue;

        const TronBikePitchPoint *previous =
            i == 0 ? start : &g_tron_bike_pitch_curve[i - 1];

        const TronBikePitchPoint *next =
            i + 2 >= point_count ? end : &g_tron_bike_pitch_curve[i + 2];

        const float span = end->seconds - start->seconds;
        const float t = (seconds - start->seconds) / span;
        const float t2 = t * t;
        const float t3 = t2 * t;

        const float start_slope =
            (end->frequency - previous->frequency) /
            (end->seconds - previous->seconds);

        const float end_slope = i + 2 >= point_count
            ? 0.0f
            : (next->frequency - start->frequency) /
                (next->seconds - start->seconds);

        return (2.0f * t3 - 3.0f * t2 + 1.0f) * start->frequency +
            (t3 - 2.0f * t2 + t) * span * start_slope +
            (-2.0f * t3 + 3.0f * t2) * end->frequency +
            (t3 - t2) * span * end_slope;
    }

    return TRON_BIKE_START_HZ;
}

static float tron_bike_noise_sample(TronAudio *audio) {
    uint32_t value = audio->noise_state;

    if (value == 0)
        value = 0x6d2b79f5U;

    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;

    audio->noise_state = value;

    return (float)(value >> 8) / 8388607.5f - 1.0f;
}

static void tron_bike_audio_processor(
    void *user_data,
    void *buffer,
    unsigned int frames
) {
    TronAudio *audio = user_data;

    if (audio == NULL || buffer == NULL || frames == 0)
        return;

    int16_t *samples = buffer;

    if (!atomic_load_explicit(&audio->active, memory_order_acquire)) {
        for (unsigned int i = 0; i < frames; i++)
            samples[i] = 0;

        return;
    }

    if (atomic_exchange_explicit(
            &audio->start_sequence_requested,
            false,
            memory_order_acq_rel)) {
        audio->phase = 0.0f;
        audio->frequency = TRON_BIKE_START_HZ;
        audio->elapsed = 0.0f;
        audio->start_elapsed = 0.0f;
        audio->dipping = false;
        audio->motor_enabled = false;

        atomic_store_explicit(
            &audio->turn_requested,
            false,
            memory_order_release
        );
    }

    if (atomic_exchange_explicit(
            &audio->turn_requested,
            false,
            memory_order_acq_rel)) {
        if (audio->motor_enabled) {
            audio->dip_start_frequency = audio->frequency;
            audio->dip_elapsed = 0.0f;
            audio->elapsed = 0.0f;
            audio->dipping = true;
        }
    }

    const float sample_dt = 1.0f / TRON_BIKE_SAMPLE_RATE;

    const float turbo_target = atomic_load_explicit(
        &audio->turbo_requested,
        memory_order_acquire
    ) ? 1.0f : 0.0f;

    const float turbo_step = sample_dt / TRON_BIKE_TURBO_RAMP_SECONDS;

    for (unsigned int i = 0; i < frames; i++) {
        float motor = 0.0f;

        if (!audio->motor_enabled) {
            audio->start_elapsed += sample_dt;

            if (audio->start_elapsed >= TRON_START_CUE_SECONDS) {
                audio->motor_enabled = true;
                audio->frequency = TRON_BIKE_START_HZ;
                audio->elapsed = 0.0f;
            }
        }

        if (audio->motor_enabled) {
            if (audio->turbo_amount < turbo_target)
                audio->turbo_amount = fminf(
                    audio->turbo_amount + turbo_step,
                    turbo_target
                );
            else if (audio->turbo_amount > turbo_target)
                audio->turbo_amount = fmaxf(
                    audio->turbo_amount - turbo_step,
                    turbo_target
                );

            if (audio->dipping) {
                float t = audio->dip_elapsed / TRON_BIKE_DIP_SECONDS;

                if (t >= 1.0f) {
                    audio->frequency = TRON_BIKE_START_HZ;
                    audio->elapsed = 0.0f;
                    audio->dipping = false;
                } else {
                    float eased = t * t * (3.0f - 2.0f * t);

                    audio->frequency = audio->dip_start_frequency +
                        (TRON_BIKE_START_HZ - audio->dip_start_frequency) * eased;

                    audio->dip_elapsed += sample_dt;
                }
            } else {
                audio->elapsed += sample_dt;
                audio->frequency = tron_bike_pitch_at(audio->elapsed);
            }

            float vibrato = 1.0f + TRON_BIKE_VIBRATO_DEPTH * sinf(
                TRON_TWO_PI * TRON_BIKE_VIBRATO_HZ * audio->elapsed
            );

            float frequency = audio->frequency *
                (1.0f + TRON_BIKE_TURBO_PITCH_BOOST * audio->turbo_amount) *
                vibrato;

            audio->phase += frequency * sample_dt;

            if (audio->phase >= 1.0f)
                audio->phase -= 1.0f;

            float phase = TRON_TWO_PI * audio->phase;

            motor = TRON_BIKE_LEVEL *
                (sinf(phase) +
                 TRON_BIKE_THIRD_HARMONIC * sinf(3.0f * phase) +
                 TRON_BIKE_FIFTH_HARMONIC * sinf(5.0f * phase)) +
                TRON_BIKE_NOISE_LEVEL * tron_bike_noise_sample(audio);
        }

        float mixed = motor;

        if (mixed > 1.0f)
            mixed = 1.0f;
        else if (mixed < -1.0f)
            mixed = -1.0f;

        samples[i] = (int16_t)(mixed * INT16_MAX);
    }
}

bool tron_audio_init(
    TronAudio *audio,
    AudioManager *manager,
    ResourceGroupHandle group
) {
    if (audio == NULL || manager == NULL)
        return false;

    *audio = (TronAudio){0};
    audio->stream = AUDIO_STREAM_HANDLE_INVALID;

    atomic_init(&audio->active, false);
    atomic_init(&audio->start_sequence_requested, false);
    atomic_init(&audio->turn_requested, false);
    atomic_init(&audio->turbo_requested, false);

    audio->frequency = TRON_BIKE_START_HZ;
    audio->noise_state = 0x6d2b79f5U;

    AudioStreamData stream_data = {
        .sample_rate = TRON_BIKE_SAMPLE_RATE,
        .sample_size = 16,
        .channels = 1,
        .processor = tron_bike_audio_processor,
        .user_data = audio
    };

    AudioStreamCreateResult result =
        audio_manager_create_stream(manager, group, stream_data);

    if (result.error != AUDIO_ERROR_NONE)
        return false;

    audio->stream = result.handle;

    return audio_manager_play_stream(manager, audio->stream);
}

void tron_audio_set_active(TronAudio *audio, bool active) {
    if (audio == NULL)
        return;

    atomic_store_explicit(&audio->active, active, memory_order_release);
}

void tron_audio_start_sequence(TronAudio *audio) {
    if (audio == NULL)
        return;

    atomic_store_explicit(
        &audio->start_sequence_requested,
        true,
        memory_order_release
    );
}

void tron_audio_request_turn(TronAudio *audio) {
    if (audio == NULL)
        return;

    atomic_store_explicit(
        &audio->turn_requested,
        true,
        memory_order_release
    );
}

void tron_audio_set_turbo(TronAudio *audio, bool enabled) {
    if (audio == NULL)
        return;

    atomic_store_explicit(
        &audio->turbo_requested,
        enabled,
        memory_order_release
    );
}
