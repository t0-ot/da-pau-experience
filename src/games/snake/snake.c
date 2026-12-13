#include <stdlib.h>

#include "games/snake/snake.h"
#include "engine/input/movement.h"
#include "engine/core/engine_context.h"
#include "games/snake/snake_logic.h"
#include "games/snake/snake_render.h"
#include "games/snake/snake_internal.h"
#include "engine/core/game_input.h"
#include "engine/animation/animation.h"
#include "engine/storage/highscore.h"
#include "engine/utils.h"

#define SNAKE_WIDTH 22
#define SNAKE_HEIGHT 20
#define SNAKE_MOVE_INTERVAL 0.12f

static animation_clip fruit_clip;
static bool fruit_clip_ready = false;

static const defaultFruit BASE_FRUIT = {
    .scoreAmt = 1
};

static const FruitSpec BASE_FRUIT_SPEC = {
    .fruitType = &BASE_FRUIT,
    .onEat = baseEat
};

static ModuleInitResult snake_init(void *state, EngineContext *engine) {
    snake_runtime *runtime = state;

    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->resources.assets = resource_group_manager_create_group(engine->groups);
    SoundLoadResult fruit_nom = audio_manager_load_sound(engine->audio, runtime->resources.assets, "assets/nom.mp3");
    TextureLoadResult fruit = asset_manager_load_texture(engine->assets, runtime->resources.assets, "assets/apple.png");

    runtime->resources.fruit_eat = fruit_nom.handle;
    runtime->resources.fruit_texture = fruit.handle;

    if (!fruit_clip_ready) {
        if (animation_clip_init(&fruit_clip, 0, 0, 7, 7, 1, 448, 448, 0.15f, ANIMATION_PLAY_ONCE) != ANIM_CLIP_SUCCESSFUL_INIT)
            return MODULE_INIT_ERROR_INITIALIZATION;
        fruit_clip_ready = true;
    }

    animation_player_init(&runtime->fruit_player, &fruit_clip);

    runtime->play_width = SNAKE_WIDTH;
    runtime->play_height = SNAKE_HEIGHT;
    runtime->move_interval = SNAKE_MOVE_INTERVAL;
    runtime->move_timer = 0.0f;
    runtime->currentHiScore = highscore_load("snake");

    runtime->snake.segments.amt = 2;
    runtime->snake.capacity = SNAKE_WIDTH * SNAKE_HEIGHT;
    runtime->snake.segments.points =
        calloc(runtime->snake.capacity, sizeof(Point));

    runtime->normalFruitSet.pointList.amt = 1;
    runtime->normalFruitSet.pointList.points =
        calloc(1, sizeof(Point));

    if (runtime->snake.segments.points == NULL ||
        runtime->normalFruitSet.pointList.points == NULL) {
        runtime->snake.alive = false;
        return MODULE_INIT_ERROR_ALLOCATION;
    }
    int start_x = runtime->play_width / 2;
    int start_y = runtime->play_height / 2;

    runtime->snake.head = 1;
    runtime->snake.tail = 0;
    runtime->snake.segments.points[0] = (Point){start_x-1, start_y};
    runtime->snake.segments.points[1] = (Point){start_x, start_y};

    runtime->has_moved = false;

    runtime->snake.alive = true;

    runtime->last_dir_input = DIR_RIGHT;
    runtime->is_moving = false;
    runtime->pending_growth = 0;

    runtime->normalFruitSet.spec = &BASE_FRUIT_SPEC;

    spawnFruit(runtime->normalFruitSet.pointList, 0, &runtime->snake, runtime->play_width, runtime->play_height, &engine->rng);

    runtime->has_won = false;
    runtime->game_over = false;

    return MODULE_INIT_SUCCESS;
}

static ModuleActionResult snake_update(void *state, const GameInput *input, float delta_time, EngineContext *engine) {
    snake_runtime *runtime = state;

    if (runtime == NULL || input == NULL ||
        runtime->snake.segments.points == NULL ||
        runtime->normalFruitSet.pointList.points == NULL)
        return MODULE_ACTION_QUIT;

    if (input->back)
        return MODULE_ACTION_FINISHED;

    if (runtime->has_won) {
        if (input->confirm) {
            handleDeath(runtime, &engine->rng);
            runtime->has_won = false;
            runtime->move_timer = 0.0f;
        }
        return MODULE_ACTION_CONTINUE;
    }
    if (runtime->game_over) {
        if (input->confirm) {
            handleDeath(runtime, &engine->rng);
            runtime->game_over = false;
            runtime->move_timer = 0.0f;
        }
        return MODULE_ACTION_CONTINUE;
    }

    latch_movement_no_reversal(&runtime->last_dir_input, runtime->buffered_dir, input, &runtime->buffered_dir_amt, MAX_INPUT_BUFFER);
    if (!runtime->is_moving) {
        if ( !has_directional_input(input) && runtime->buffered_dir_amt == 0) {
            return MODULE_ACTION_CONTINUE;
        } else if (!input->left_pressed)
            runtime->is_moving = 1;
    }
    if (runtime->fruit_player.is_finished) {
        animation_player_reset(&runtime->fruit_player);
    }

    if (!runtime->fruit_player.is_playing &&
        runtime->fruit_random_timer <= 0.0f) {

        if (rnd_pcg_nextf(&engine->rng) < 0.20f) {
            animation_player_play(&runtime->fruit_player);
        }

        runtime->fruit_random_timer = 2.0f;
    }

    runtime->fruit_random_timer -= delta_time;

    runtime->move_timer += delta_time;
    animation_player_update(&runtime->fruit_player, delta_time);
    if (runtime->move_timer >= runtime->move_interval) {
        runtime->move_timer -= runtime->move_interval;

        consume_buffer_input(&runtime->last_dir_input, runtime->buffered_dir, &runtime->buffered_dir_amt);
        if (!move_entity_segments(&runtime->snake, grid_dir_to_point(runtime->last_dir_input), runtime->play_width, runtime->play_height)) {
            runtime->snake.alive = false;
        }
        runtime->has_moved = true;
        if (runtime->snake.alive) {
            runtime->has_moved = true;

            if (runtime->pending_growth > 0) {
                grow_entity(&runtime->snake);
                runtime->pending_growth--;
            } else {
                advance_entity_tail(&runtime->snake);
            }
            int fruit_collision = collisionCheckOne(&runtime->normalFruitSet.pointList, &runtime->snake.segments, 0, runtime->snake.head);

            if (fruit_collision > 0) {
                if (!handleFruitCollision(&runtime->normalFruitSet, &runtime->snake, fruit_collision, runtime->play_width, runtime->play_height, &runtime->pending_growth, &engine->rng))
                    return MODULE_ACTION_ERROR_ALLOCATION;

                audio_manager_play_sound(engine->audio, runtime->resources.fruit_eat);
            }

            runtime->snake.alive = check_seg_entity_life(&runtime->snake, grid_dir_to_point(runtime->last_dir_input), runtime->play_width, runtime->play_height);

            if (runtime->snake.alive && runtime->snake.segments.amt >= runtime->snake.capacity) {
                runtime->has_won = true;
                runtime->currentHiScore = hiScoreCounter(runtime->snake.segments.amt, &runtime->currentHiScore);
                return MODULE_ACTION_CONTINUE;
            }
        }

        if (!runtime->snake.alive){
            runtime->game_over = 1;
            runtime->move_timer = 0.0f;
        }
    }
    runtime->currentHiScore = hiScoreCounter(runtime->snake.segments.amt, &runtime->currentHiScore);
    return MODULE_ACTION_CONTINUE;
}

static void snake_draw(void *state, EngineContext *engine) {
    snake_runtime *runtime = state;

    if (runtime == NULL || !runtime->snake.segments.points ||
        (runtime->normalFruitSet.pointList.amt > 0 && !runtime->normalFruitSet.pointList.points))
        return;

    snake_render_game(runtime, engine);
}

static void snake_cleanup(void *state, EngineContext *engine) {
    snake_runtime *runtime = state;

    if (runtime == NULL)
        return;

    resource_group_manager_destroy_group(engine->groups, runtime->resources.assets);
    free(runtime->snake.segments.points);
    runtime->snake.segments.points = NULL;

    free(runtime->normalFruitSet.pointList.points);
    runtime->normalFruitSet.pointList.points = NULL;
}

const GameModule snake_module = {
    .state_size = sizeof(snake_runtime),
    .init = snake_init,
    .update = snake_update,
    .draw = snake_draw,
    .cleanup = snake_cleanup
};
