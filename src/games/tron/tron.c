#include <stdlib.h>
#include <stdint.h>
#include <stdatomic.h>
#include <math.h>

#include "raylib.h"
#include "engine/renderer/renderer.h"
#include "engine/input/input.h"
#include "engine/input/movement.h"
#include "engine/core/engine_context.h"
#include "games/tron/tron.h"
#include "games/tron/tron_internal.h"
#include "games/tron/tron_logic.h"
#include "games/tron/tron_render.h"
#include "engine/animation/animation.h"

#define TRON_MOVE_INTERVAL 0.10f
#define TRON_BIKE_SAMPLE_RATE 44100.0f
#define TRON_BIKE_START_HZ 92.4f
#define TRON_BIKE_TOP_HZ 116.0f
#define TRON_BIKE_VIBRATO_HZ 0.45f
#define TRON_BIKE_VIBRATO_DEPTH 0.006f
#define TRON_BIKE_THIRD_HARMONIC 0.85f
#define TRON_BIKE_FIFTH_HARMONIC 0.17f
#define TRON_BIKE_NOISE_LEVEL 0.025f
#define TRON_BIKE_LEVEL 0.11f
#define TRON_BIKE_DIP_SECONDS 0.24f
#define TRON_BIKE_TURBO_PITCH_BOOST 0.20f
#define TRON_BIKE_TURBO_RAMP_SECONDS 0.12f
#define TRON_START_CUE_SECONDS 2.12f
#define TRON_START_CUE_FIRST_HIT 0.13f
#define TRON_START_CUE_HIT_GAP 0.50f
#define TRON_START_CUE_HIT_COUNT 4
#define TRON_TWO_PI 6.28318530718f

static animation_clip lightcycle_explode_clip;
static bool lightcycle_explode_clip_ready = false;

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

typedef struct {
    AudioStream stream;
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
} TronBikeSynth;

static TronBikeSynth g_tron_bike = {0};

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

static float tron_bike_noise_sample(void) {
    uint32_t value = g_tron_bike.noise_state;
    if (value == 0)
        value = 0x6d2b79f5U;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    g_tron_bike.noise_state = value;
    return (float)(value >> 8) / 8388607.5f - 1.0f;
}

static void tron_bike_audio_callback(void *buffer, unsigned int frames) {
    if (frames == 0)
        return;

    int16_t *samples = buffer;
    if (!atomic_load_explicit(&g_tron_bike.active, memory_order_acquire)) {
        for (unsigned int i = 0; i < frames; i++)
            samples[i] = 0;
        return;
    }

    if (atomic_exchange_explicit(
            &g_tron_bike.start_sequence_requested,
            false,
            memory_order_acq_rel)) {
        g_tron_bike.phase = 0.0f;
        g_tron_bike.frequency = TRON_BIKE_START_HZ;
        g_tron_bike.elapsed = 0.0f;
        g_tron_bike.start_elapsed = 0.0f;
        g_tron_bike.dipping = false;
        g_tron_bike.motor_enabled = false;
        atomic_store_explicit(&g_tron_bike.turn_requested, false, memory_order_release);
    }

    if (atomic_exchange_explicit(&g_tron_bike.turn_requested, false, memory_order_acq_rel)) {
        if (g_tron_bike.motor_enabled) {
            g_tron_bike.dip_start_frequency = g_tron_bike.frequency;
            g_tron_bike.dip_elapsed = 0.0f;
            g_tron_bike.elapsed = 0.0f;
            g_tron_bike.dipping = true;
        }
    }

    const float sample_dt = 1.0f / TRON_BIKE_SAMPLE_RATE;
    const float turbo_target = atomic_load_explicit(
        &g_tron_bike.turbo_requested,
        memory_order_acquire
    ) ? 1.0f : 0.0f;
    const float turbo_step = sample_dt / TRON_BIKE_TURBO_RAMP_SECONDS;
    for (unsigned int i = 0; i < frames; i++) {
        float motor = 0.0f;

        if (!g_tron_bike.motor_enabled) {
            g_tron_bike.start_elapsed += sample_dt;
            if (g_tron_bike.start_elapsed >= TRON_START_CUE_SECONDS) {
                g_tron_bike.motor_enabled = true;
                g_tron_bike.frequency = TRON_BIKE_START_HZ;
                g_tron_bike.elapsed = 0.0f;
            }
        }

        if (g_tron_bike.motor_enabled) {
            if (g_tron_bike.turbo_amount < turbo_target)
                g_tron_bike.turbo_amount = fminf(
                    g_tron_bike.turbo_amount + turbo_step,
                    turbo_target
                );
            else if (g_tron_bike.turbo_amount > turbo_target)
                g_tron_bike.turbo_amount = fmaxf(
                    g_tron_bike.turbo_amount - turbo_step,
                    turbo_target
                );

            if (g_tron_bike.dipping) {
                float t = g_tron_bike.dip_elapsed / TRON_BIKE_DIP_SECONDS;
                if (t >= 1.0f) {
                    g_tron_bike.frequency = TRON_BIKE_START_HZ;
                    g_tron_bike.elapsed = 0.0f;
                    g_tron_bike.dipping = false;
                } else {
                    float eased = t * t * (3.0f - 2.0f * t);
                    g_tron_bike.frequency = g_tron_bike.dip_start_frequency +
                        (TRON_BIKE_START_HZ - g_tron_bike.dip_start_frequency) * eased;
                    g_tron_bike.dip_elapsed += sample_dt;
                }
            } else {
                g_tron_bike.elapsed += sample_dt;
                g_tron_bike.frequency = tron_bike_pitch_at(g_tron_bike.elapsed);
            }

            float vibrato = 1.0f + TRON_BIKE_VIBRATO_DEPTH * sinf(
                TRON_TWO_PI * TRON_BIKE_VIBRATO_HZ * g_tron_bike.elapsed
            );
            float frequency = g_tron_bike.frequency *
                (1.0f + TRON_BIKE_TURBO_PITCH_BOOST * g_tron_bike.turbo_amount) *
                vibrato;
            g_tron_bike.phase += frequency * sample_dt;
            if (g_tron_bike.phase >= 1.0f)
                g_tron_bike.phase -= 1.0f;

            float phase = TRON_TWO_PI * g_tron_bike.phase;
            motor = TRON_BIKE_LEVEL *
                (sinf(phase) +
                 TRON_BIKE_THIRD_HARMONIC * sinf(3.0f * phase) +
                 TRON_BIKE_FIFTH_HARMONIC * sinf(5.0f * phase)) +
                TRON_BIKE_NOISE_LEVEL * tron_bike_noise_sample();
        }

        float mixed = motor;
        if (mixed > 1.0f)
            mixed = 1.0f;
        else if (mixed < -1.0f)
            mixed = -1.0f;
        samples[i] = (int16_t)(mixed * INT16_MAX);
    }
}

static void tron_play_dun(AudioManager *audio, SoundHandle sound) {
    if (!audio_manager_play_sound(audio, sound))
        TraceLog(LOG_ERROR, "Failed to play Tron dun sound");
}

static ModuleInitResult tron_init(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;

    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->resources.assets = resource_group_manager_create_group(engine->groups);

    SoundLoadResult tron_win_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/tronwin.mp3");
    SoundLoadResult tron_lose_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/tronlose.mp3");
    SoundLoadResult tron_dun_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/trondun2.mp3");
    SoundLoadResult tron_explodelage_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/tronexplode.mp3");

    runtime->resources.tron_winning_sfx = tron_win_sfx.handle;
    runtime->resources.tron_losing_sfx = tron_lose_sfx.handle;
    runtime->resources.tron_dun_sfx = tron_dun_sfx.handle;
    runtime->resources.tron_explode_sfx = tron_explodelage_sfx.handle;

    TextureLoadResult player_cycle_texture = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/lightcycle_player.png");
    TextureLoadResult enemy_cycle_texture = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/lightcycle_enemy.png");
    TextureLoadResult lightcycle_exploding_texture = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/tronexplosion.png");

    runtime->resources.explosion_texture = lightcycle_exploding_texture.handle;
    runtime->resources.player_texture = player_cycle_texture.handle;
    runtime->resources.enemy_texture = enemy_cycle_texture.handle;

    if (!lightcycle_explode_clip_ready) {
        if (animation_clip_init(&lightcycle_explode_clip, 0, 0, 7, 7, 1, 48, 48, 0.15f, ANIMATION_PLAY_ONCE) != ANIM_CLIP_SUCCESSFUL_INIT)
            return MODULE_INIT_ERROR_INITIALIZATION;
        lightcycle_explode_clip_ready = true;
    }

    animation_player_init(&runtime->player_explosion_player, &lightcycle_explode_clip);

    runtime->attempt_number = 1;
    runtime->player.segments.amt = 1;
    runtime->player.capacity = TRON_WIDTH * TRON_HEIGHT;
    runtime->player.segments.points = calloc(runtime->player.capacity, sizeof(Point));

    if (runtime->player.segments.points == NULL)
        return MODULE_INIT_ERROR_ALLOCATION;

    runtime->view_enemies.enemy = runtime->enemy;
    runtime->view_enemies.enemy_amt = 1;

    runtime->player.head = 0;
    runtime->player.tail = 0;
    runtime->player.alive = true;

    runtime->player.segments.points[0] = (Point){TRON_WIDTH / 2, 25};

    for (int i = 0; i < 3; i++) {
        runtime->enemy[i].head = 0;
        runtime->enemy[i].tail = 0;
        runtime->enemy[i].segments.amt = 1;
        runtime->enemy[i].capacity = TRON_WIDTH * TRON_HEIGHT;
        runtime->enemy[i].segments.points = calloc(runtime->enemy[i].capacity, sizeof(Point));
        runtime->enemy[i].alive = true;
        animation_player_init(&runtime->enemy_explosion_player[i], &lightcycle_explode_clip);

        if (runtime->enemy[i].segments.points == NULL)
            return MODULE_INIT_ERROR_ALLOCATION;

        runtime->enemy[i].segments.points[0] = (Point){
            enemy_start_x[i], enemy_start_y[i]
        };
    }

    runtime->last_dir_input = DIR_UP;

    // Direction buffer initialization
    for (int i = 0; i < MAX_INPUT_BUFFER; i++)
        runtime->buffered_dir[i] = DIR_NONE;
    runtime->buffered_dir_amt = 0;

    runtime->toggle_turbo = 0;
    runtime->level = 1;
    runtime->enemy_distracted = 75;
    runtime->enemy_move_timer = 0.0f;
    runtime->enemy_move_interval = 0.20f;

    runtime->move_timer = 0.0f;
    runtime->move_interval = TRON_MOVE_INTERVAL;
    runtime->intro_timer = 2.0f;
    runtime->intro_cue_elapsed = 0.0f;
    runtime->intro_cue_hit_count = 0;
    runtime->level_starting = 1;
    runtime->is_playing_win_sfx = false;
    runtime->is_playing_lose_sfx = false;
    runtime->game_over = false;
    runtime->intro_cue_triggered = false;
    runtime->enemy_just_died = false;

    SetAudioStreamBufferSizeDefault(1024);
    g_tron_bike.stream = LoadAudioStream((unsigned int)TRON_BIKE_SAMPLE_RATE, 16, 1);
    if (!IsAudioStreamValid(g_tron_bike.stream)) {
        TraceLog(LOG_ERROR, "Failed to initialize Tron bike audio");
        free(runtime->player.segments.points);
        for (int i = 0; i < 3; i++)
            free(runtime->enemy[i].segments.points);
        resource_group_manager_destroy_group(engine->groups, runtime->resources.assets);
        return MODULE_INIT_ERROR_INITIALIZATION;
    }
    atomic_store_explicit(&g_tron_bike.active, false, memory_order_release);
    atomic_store_explicit(&g_tron_bike.start_sequence_requested, false, memory_order_release);
    atomic_store_explicit(&g_tron_bike.turn_requested, false, memory_order_release);
    atomic_store_explicit(&g_tron_bike.turbo_requested, false, memory_order_release);
    SetAudioStreamCallback(g_tron_bike.stream, tron_bike_audio_callback);
    PlayAudioStream(g_tron_bike.stream);

    return MODULE_INIT_SUCCESS;
}

static ModuleActionResult tron_update(
    void *state,
    const GameInput *input,
    float delta_time,
    EngineContext *engine
) {
    tron_runtime *runtime = state;

    if (runtime == NULL || input == NULL ||
        runtime->player.segments.points == NULL)
        return MODULE_ACTION_QUIT;

    if (input->back)
        return MODULE_ACTION_FINISHED;

    if (runtime->level_starting) {
        if (!runtime->intro_cue_triggered) {
            runtime->intro_cue_triggered = true;
            runtime->intro_cue_elapsed = 0.0f;
            runtime->intro_cue_hit_count = 0;
            atomic_store_explicit(&g_tron_bike.start_sequence_requested, true, memory_order_release);
            atomic_store_explicit(&g_tron_bike.active, true, memory_order_release);
        }
        runtime->intro_cue_elapsed += delta_time;
        while (runtime->intro_cue_hit_count < TRON_START_CUE_HIT_COUNT) {
            float hit_time = TRON_START_CUE_FIRST_HIT +
                runtime->intro_cue_hit_count * TRON_START_CUE_HIT_GAP;
            if (runtime->intro_cue_elapsed < hit_time)
                break;
            tron_play_dun(engine->audio, runtime->resources.tron_dun_sfx);
            runtime->intro_cue_hit_count++;
        }
        runtime->intro_timer -= delta_time;

        if (runtime->intro_timer <= 0.0f) {
            runtime->level_starting = 0;
            runtime->intro_cue_triggered = false;
        }

        return MODULE_ACTION_CONTINUE;
    }
    for (int i = 0; i < runtime->view_enemies.enemy_amt; i++) {
        if(!runtime->view_enemies.enemy[i].alive)
            animation_player_update(&runtime->enemy_explosion_player[i], delta_time);
    }
    animation_player_update(&runtime->player_explosion_player, delta_time);
    if (runtime->game_over) {
        atomic_store_explicit(&g_tron_bike.active, false, memory_order_release);
        if (runtime->is_playing_lose_sfx && !audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_losing_sfx)) {
            runtime->is_playing_lose_sfx = false;
        }
        if (input->confirm && !audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_losing_sfx)) {
            handle_player_death(runtime, TRON_WIDTH);
            runtime->attempt_number++;
            runtime->game_over = false;
        }
        return MODULE_ACTION_CONTINUE;
    }
    if (all_enemies_dead(runtime)) {
        atomic_store_explicit(&g_tron_bike.active, false, memory_order_release);
        if (!runtime->is_playing_win_sfx) {
            audio_manager_play_sound(engine->audio, runtime->resources.tron_winning_sfx);
            runtime->is_playing_win_sfx = true;
        } else if (!audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_winning_sfx)) {
            runtime->is_playing_win_sfx = false;
            advance_tron_level(runtime, TRON_WIDTH);
        }
        return MODULE_ACTION_CONTINUE;
    }
    if (input->action) {
        runtime->toggle_turbo = !runtime->toggle_turbo;
        atomic_store_explicit(
            &g_tron_bike.turbo_requested,
            runtime->toggle_turbo,
            memory_order_release
        );
        tron_play_dun(engine->audio, runtime->resources.tron_dun_sfx);
    }
    runtime->move_timer += delta_time;
    runtime->enemy_move_timer += delta_time;
    latch_movement_no_reversal(&runtime->last_dir_input, runtime->buffered_dir, input, &runtime->buffered_dir_amt, 3);
    if (runtime->toggle_turbo)
        runtime->move_interval = 0.05f;
    else
        runtime->move_interval = 0.10f;

    if (runtime->move_timer >= runtime->move_interval) {
        runtime->move_timer -= runtime->move_interval;

        GridDirection previous_direction = runtime->last_dir_input;
        consume_buffer_input(&runtime->last_dir_input, runtime->buffered_dir, &runtime->buffered_dir_amt);
        bool turned = runtime->last_dir_input != previous_direction;
        update_tron_player(runtime);
        if (!runtime->player.alive) {
            atomic_store_explicit(&g_tron_bike.active, false, memory_order_release);
            if (runtime->is_playing_lose_sfx && !audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_losing_sfx))
                audio_manager_play_sound(engine->audio, runtime->resources.tron_losing_sfx);
            audio_manager_play_sound(engine->audio, runtime->resources.tron_explode_sfx);
            animation_player_play(&runtime->player_explosion_player);
            return MODULE_ACTION_CONTINUE;
        }
        if (turned)
            atomic_store_explicit(&g_tron_bike.turn_requested, true, memory_order_release);
    }
    if (runtime->enemy_move_timer >= runtime->enemy_move_interval) {
        runtime->enemy_move_timer -= runtime->enemy_move_interval;
        enemy_lightcycle_ai(
            &runtime->view_enemies,
            &runtime->player,
            runtime->enemy_distracted,
            TRON_WIDTH,
            TRON_HEIGHT,
            &runtime->enemy_just_died,
            runtime->view_enemies.isExploding
        );
        if (runtime->enemy_just_died) {
            audio_manager_play_sound(engine->audio, runtime->resources.tron_explode_sfx);
            runtime->enemy_just_died = false;
            for (int i = 0; i < runtime->view_enemies.enemy_amt; i++)
                if (!runtime->view_enemies.enemy[i].alive)
                    animation_player_play(&runtime->enemy_explosion_player[i]);
        }
    }
    atomic_store_explicit(&g_tron_bike.active, true, memory_order_release);
    return MODULE_ACTION_CONTINUE;
}

static void tron_draw(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;
    if (runtime == NULL || runtime->player.segments.points == NULL)
        return;

    tron_render_game(engine, runtime);
}

static void tron_cleanup(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;

    if (runtime == NULL)
        return;

    atomic_store_explicit(&g_tron_bike.active, false, memory_order_release);
    if (IsAudioStreamValid(g_tron_bike.stream)) {
        StopAudioStream(g_tron_bike.stream);
        UnloadAudioStream(g_tron_bike.stream);
    }

    free(runtime->player.segments.points);

    for (int i = 0; i < 3; i++)
        free(runtime->enemy[i].segments.points);
    resource_group_manager_destroy_group(engine->groups, runtime->resources.assets);
}

const GameModule tron_module = {
    .state_size = sizeof(tron_runtime),
    .init = tron_init,
    .update = tron_update,
    .draw = tron_draw,
    .cleanup = tron_cleanup
};
