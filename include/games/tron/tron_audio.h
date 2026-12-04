
#ifndef TRON_AUDIO_H
#define TRON_AUDIO_H

#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>

#include "engine/audio/audio_manager.h"
#include "engine/audio/audio_stream.h"

/**
 * @brief Procedural lightcycle engine audio state.
 */
typedef struct {
    AudioStreamHandle stream;

    atomic_bool active;
    atomic_bool start_sequence_requested;
    atomic_bool turn_requested;
    atomic_bool turbo_requested;

    float phase;
    float frequency;
    float elapsed;
    float start_elapsed;
    float dip_elapsed;
    float dip_start_frequency;
    float turbo_amount;

    uint32_t noise_state;

    bool motor_enabled;
    bool dipping;
} TronAudio;

/**
 * @brief Initializes the lightcycle audio stream.
 *
 * The stream is owned by the supplied resource group.
 */
bool tron_audio_init(
    TronAudio *audio,
    AudioManager *manager,
    ResourceGroupHandle group
);

void tron_audio_set_active(TronAudio *audio, bool active);
void tron_audio_start_sequence(TronAudio *audio);
void tron_audio_request_turn(TronAudio *audio);
void tron_audio_set_turbo(TronAudio *audio, bool enabled);

#endif
 // TRON_AUDIO_H
