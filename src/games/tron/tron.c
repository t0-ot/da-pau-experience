#include <stdlib.h>

#include "engine/renderer/renderer.h"
#include "engine/input/input.h"
#include "engine/input/movement.h"
#include "engine/core/engine_context.h"
#include "games/tron/tron.h"
#include "games/tron/tron_internal.h"
#include "games/tron/tron_logic.h"
#include "games/tron/tron_render.h"

#define TRON_MOVE_INTERVAL 0.10f

static ModuleInitResult tron_init(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;

    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->resources.assets = resource_group_manager_create_group(engine->groups);

    SoundLoadResult tron_win_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/tronwin.mp3");
    SoundLoadResult tron_lose_sfx = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/tronlose.mp3");

    runtime->resources.tron_winning_sfx = tron_win_sfx.handle;
    runtime->resources.tron_losing_sfx = tron_lose_sfx.handle;

    TextureLoadResult player_cycle_texture = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/lightcycle_player.png");
    TextureLoadResult enemy_cycle_texture = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/lightcycle_enemy.png");
    runtime->resources.player_texture = player_cycle_texture.handle;
    runtime->resources.enemy_texture = enemy_cycle_texture.handle;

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
    runtime->intro_timer = 3.0f;
    runtime->level_starting = 1;
    runtime->is_playing_win_sfx = false;
    runtime->is_playing_lose_sfx = false;
    runtime->game_over = false;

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

    if (input->action)
        runtime->toggle_turbo = !runtime->toggle_turbo;

    if (runtime->level_starting) {
        runtime->intro_timer -= delta_time;

        if (runtime->intro_timer <= 0.0f)
            runtime->level_starting = 0;

        return MODULE_ACTION_CONTINUE;
    }
    if (runtime->game_over) {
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
        if (!runtime->is_playing_win_sfx) {
            audio_manager_play_sound(engine->audio, runtime->resources.tron_winning_sfx);
            runtime->is_playing_win_sfx = true;
        } else if (!audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_winning_sfx)) {
            runtime->is_playing_win_sfx = false;
            advance_tron_level(runtime, TRON_WIDTH);
        }
        return MODULE_ACTION_CONTINUE;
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

        consume_buffer_input(&runtime->last_dir_input, runtime->buffered_dir, &runtime->buffered_dir_amt);
        update_tron_player(runtime);
        if (!runtime->player.alive) {
            if (runtime->is_playing_lose_sfx && !audio_manager_is_sound_playing(engine->audio, runtime->resources.tron_losing_sfx))
                audio_manager_play_sound(engine->audio, runtime->resources.tron_losing_sfx);
            return MODULE_ACTION_CONTINUE;
        }
    }
    if (runtime->enemy_move_timer >= runtime->enemy_move_interval) {
        runtime->enemy_move_timer -= runtime->enemy_move_interval;
        enemy_lightcycle_ai(
            &runtime->view_enemies,
            &runtime->player,
            runtime->enemy_distracted,
            TRON_WIDTH,
            TRON_HEIGHT
        );
    }
    return MODULE_ACTION_CONTINUE;
}

static void tron_draw(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;
    if (runtime == NULL || runtime->player.segments.points == NULL)
        return;

    tron_render_game(engine->assets, runtime);
}

static void tron_cleanup(void *state, EngineContext *engine) {
    tron_runtime *runtime = state;

    if (runtime == NULL)
        return;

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
