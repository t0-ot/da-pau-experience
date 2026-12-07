#include <stdlib.h>

#include "engine/renderer/renderer.h"
#include "engine/input/input.h"
#include "engine/input/movement.h"
#include "engine/core/engine_context.h"
#include "games/tron/tron.h"
#include "games/tron/tron_internal.h"
#include "games/tron/tron_logic.h"
#include "games/tron/tron_render.h"
#include "games/tron/tron_audio.h"
#include "engine/animation/animation.h"

#define TRON_MOVE_INTERVAL 0.10f

#define TRON_START_CUE_FIRST_HIT 0.13f
#define TRON_START_CUE_HIT_GAP 0.50f
#define TRON_START_CUE_HIT_COUNT 4

static animation_clip lightcycle_explode_clip;
static bool lightcycle_explode_clip_ready = false;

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
    runtime->has_moved = false;

    if (!tron_audio_init(&runtime->audio, engine->audio, runtime->resources.assets)) {

        resource_group_manager_destroy_group(
            engine->groups,
            runtime->resources.assets
        );

        free(runtime->player.segments.points);

        for (int i = 0; i < 3; i++)
            free(runtime->enemy[i].segments.points);

        return MODULE_INIT_ERROR_INITIALIZATION;
    }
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
            tron_audio_start_sequence(&runtime->audio);
            tron_audio_set_active(&runtime->audio, true);
        }
        runtime->intro_cue_elapsed += delta_time;
        while (runtime->intro_cue_hit_count < TRON_START_CUE_HIT_COUNT) {
            float hit_time = TRON_START_CUE_FIRST_HIT +
                (float)runtime->intro_cue_hit_count * TRON_START_CUE_HIT_GAP;
            if (runtime->intro_cue_elapsed < hit_time)
                break;
            audio_manager_play_sound(engine->audio, runtime->resources.tron_dun_sfx);
            runtime->intro_cue_hit_count++;
        }
        runtime->intro_timer -= delta_time;

        if (runtime->intro_timer <= 0.0f) {
            runtime->level_starting = 0;
            runtime->intro_cue_triggered = false;
        }

        return MODULE_ACTION_CONTINUE;
    }

    // Update da animations
    for (int i = 0; i < runtime->view_enemies.enemy_amt; i++) {
        if(!runtime->view_enemies.enemy[i].alive)
            animation_player_update(&runtime->enemy_explosion_player[i], delta_time);
    }
    animation_player_update(&runtime->player_explosion_player, delta_time);

    if (runtime->game_over) {
        tron_audio_set_active(&runtime->audio, false);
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
        tron_audio_set_active(&runtime->audio, false);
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
        tron_audio_set_turbo(&runtime->audio, runtime->toggle_turbo);
        audio_manager_play_sound(engine->audio, runtime->resources.tron_dun_sfx);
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
            tron_audio_set_active(&runtime->audio, false);
            if (runtime->is_playing_lose_sfx && !audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_losing_sfx))
                audio_manager_play_sound(engine->audio, runtime->resources.tron_losing_sfx);
            audio_manager_play_sound(engine->audio, runtime->resources.tron_explode_sfx);
            animation_player_play(&runtime->player_explosion_player);
            return MODULE_ACTION_CONTINUE;
        }
        if (turned)
            tron_audio_request_turn(&runtime->audio);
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
        if (!runtime->enemy_has_moved)
            runtime->has_moved = true;
        if (runtime->enemy_just_died) {
            audio_manager_play_sound(engine->audio, runtime->resources.tron_explode_sfx);
            runtime->enemy_just_died = false;
            for (int i = 0; i < runtime->view_enemies.enemy_amt; i++)
                if (!runtime->view_enemies.enemy[i].alive)
                    animation_player_play(&runtime->enemy_explosion_player[i]);
        }
    }
    tron_audio_set_active(&runtime->audio, true);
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

    tron_audio_set_active(&runtime->audio, false);

    resource_group_manager_destroy_group(
        engine->groups,
        runtime->resources.assets
    );

    free(runtime->player.segments.points);

    for (int i = 0; i < 3; i++)
        free(runtime->enemy[i].segments.points);
}

const GameModule tron_module = {
    .state_size = sizeof(tron_runtime),
    .init = tron_init,
    .update = tron_update,
    .draw = tron_draw,
    .cleanup = tron_cleanup
};
