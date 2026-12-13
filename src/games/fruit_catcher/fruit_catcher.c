/**
 * @file fruit_catcher.c
 * @brief Main module entry points, ResourceGroup lifecycle, and GameModule vtable for Fruit Catcher.
 */
#include "raylib.h"
#include "rnd.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"
#include "games/fruit_catcher/fruit_catcher.h"
#include "engine/core/engine_context.h"
#include "engine/renderer/renderer.h"
#include "engine/core/game_input.h"
#include "engine/core/game_types.h"
#include "engine/utils.h"
#include "engine/storage/highscore.h"


#define CATCHER_MOVEMENT_SPEED 0.01

#define FRUIT_SPEED 0.12f

/** @brief Texture handles owned by one Fruit Catcher session. */
typedef struct {
    ResourceGroupHandle assets; /**< Group owning this session's textures. */

    TextureHandle fruit_texture; /**< Regular fruit sprite. */
    TextureHandle bad_fruit_texture; /**< Hazard fruit sprite. */
    TextureHandle background_texture; /**< Playfield background. */
    TextureHandle fruit_catcher_texture; /**< Player catcher sprite. */

} fruit_catcher_textures;

/** @brief Mutable gameplay and resource state for one Fruit Catcher session. */
typedef struct {
    fruit_catcher_textures textures; /**< Session-owned texture resources. */
    Point_list fruits; /**< Active falling fruit positions. */

    Point catcher; /**< Player catcher position. */
    Point lastDirInput; /**< Most recently applied movement direction. */
    Point bad_apple; /**< Current hazard position. */

    int score; /**< Current score. */
    int current_hiscore; /**< Persisted high score. */
    int life; /**< Remaining lives. */

    float fruit_timer; /**< Time accumulated toward the next fruit movement. */
    float fruit_interval; /**< Time between fruit movement steps. */
    float player_move_timer; /**< Time accumulated toward player movement. */
    float player_move_interval; /**< Time between player movement steps. */
    float bad_apple_timer; /**< Time remaining before the next hazard appears. */
    float bad_apple_run_timer; /**< Time accumulated toward the next hazard movement. */
    float bad_apple_interval; /**< Time between hazard movement steps. */

    bool bad_apple_active; /**< Whether the hazard is currently falling. */
} catcher_runtime;


static int clamp_int(int val, int min_val, int max_val) {
    if (val < min_val) return min_val;
    if (val > max_val) return max_val;
    return val;
}

static bool spawn_catcher_fruit(Point_list *fruits, int fruitNumber, int play_width, int startY, rnd_pcg_t *rng) {
    if (!fruits || !fruits->points || fruits->amt == 0) {
        return false;
    }
    if (fruitNumber < 0 || fruitNumber >= fruits->amt) {
        return false;
    }

    int min_x = 30;
    int max_x = play_width - 128;
    if (max_x < min_x) {
        max_x = min_x;
    }

    int new_x = rnd_pcg_range(rng, min_x, max_x);
    int max_dx = 550;

    for (int i = 0; i < fruits->amt; i++) {
        if (i == fruitNumber) continue;

        int other_x = (int)fruits->points[i].posX;
        int dx = new_x - other_x;

        if (abs(dx) > max_dx) {
            int dir = (dx >= 0) ? 1 : -1;
            new_x = clamp_int(other_x + dir * max_dx, min_x, max_x);
        }

    }

    fruits->points[fruitNumber].posX = new_x;
    fruits->points[fruitNumber].posY = startY;
    return true;
}

static ModuleInitResult catcher_init(void *state, EngineContext *engine) {
    catcher_runtime *runtime = state;

    runtime->textures.assets = resource_group_manager_create_group(engine->groups);

    TextureLoadResult fruit = asset_manager_load_texture(engine->assets, runtime->textures.assets, "assets/apple.png");
    TextureLoadResult badfruit = asset_manager_load_texture(engine->assets, runtime->textures.assets, "assets/bad_apple.png");
    TextureLoadResult background = asset_manager_load_texture(engine->assets, runtime->textures.assets, "assets/background.png");
    TextureLoadResult catcher = asset_manager_load_texture(engine->assets, runtime->textures.assets, "assets/fruit_catcher.png");

    runtime->textures.fruit_texture = fruit.handle;
    runtime->textures.bad_fruit_texture = badfruit.handle;
    runtime->textures.background_texture = background.handle;
    runtime->textures.fruit_catcher_texture = catcher.handle;


    runtime->score = 0;
    runtime->current_hiscore = highscore_load("fruit catcher");
    runtime->life = 5;
    runtime->fruits.amt = 1;
    runtime->fruits.points = calloc(runtime->fruits.amt, sizeof(Point));

    if (runtime->fruits.points == NULL) {
        return MODULE_INIT_ERROR_ALLOCATION;
    }

    runtime->fruit_timer = 0;
    runtime->fruit_interval = FRUIT_SPEED;

    runtime->player_move_timer = 0;
    runtime->player_move_interval = CATCHER_MOVEMENT_SPEED;

    runtime->catcher.posX = GetScreenWidth()/2 - 100;
    runtime->catcher.posY = 650;

    runtime->bad_apple_active = false;
    runtime->bad_apple_timer = (float)rnd_pcg_range(&engine->rng, 4, 9);
    runtime->bad_apple_run_timer = 0.0f;
    runtime->bad_apple_interval = FRUIT_SPEED;
    runtime->bad_apple.posY = -200;

    return MODULE_INIT_SUCCESS;
}

static void save_if_high_score(catcher_runtime *runtime) {
    if (runtime->score > runtime->current_hiscore) {
        runtime->current_hiscore = runtime->score;
        highscore_save("fruit catcher", runtime->current_hiscore);
    }
}

static ModuleActionResult catcher_upd(void *state, const GameInput *input, float delta_time, EngineContext *engine) {
    catcher_runtime *runtime = state;

    if (input->back)
        return MODULE_ACTION_FINISHED;

    runtime->player_move_timer += delta_time;
    runtime->fruit_timer += delta_time;

    for (int i = 0; i < runtime->fruits.amt; i++) {
        if (runtime->fruits.points[i].posX == 0 && runtime->fruits.points[i].posY == 0)
            spawn_catcher_fruit(&runtime->fruits, i, GetScreenWidth(), 0, &engine->rng);
    }

    if (runtime->player_move_timer >= runtime->player_move_interval) {
        runtime->player_move_timer -= runtime->player_move_interval;

        if (input->right_held) runtime->catcher.posX = (runtime->catcher.posX + 230 < GetScreenWidth() - 28) ? runtime->catcher.posX + 30 : GetScreenWidth() - 208;
        if (input->left_held)  runtime->catcher.posX = (runtime->catcher.posX - 30 > 28) ? runtime->catcher.posX - 30 : 29;
    }

    if (runtime->fruit_timer >= runtime->fruit_interval) {
        runtime->fruit_timer -= runtime->fruit_interval;
        for (int i = 0; i < runtime->fruits.amt; i++) {
            runtime->fruits.points[i].posY += 30;
        }
    }

    Rectangle catcher = {(float)runtime->catcher.posX, (float)runtime->catcher.posY, 200, 20};

    for (int i = 0; i < runtime->fruits.amt; i++) {
        if (CheckCollisionRecs(catcher, (Rectangle){(float)runtime->fruits.points[i].posX, (float)runtime->fruits.points[i].posY, 100, 100})) {
            spawn_catcher_fruit(&runtime->fruits, i, GetScreenWidth(), 0, &engine->rng);
            runtime->score++;
            save_if_high_score(runtime);

            if (runtime->score % 15 == 0 && runtime->fruits.amt < 6) {
                runtime->fruits.amt++;
                if (!objectPointResize(&runtime->fruits)) {
                    runtime->fruits.amt--;
                    return MODULE_ACTION_ERROR_ALLOCATION;
                }

                int delayedY = -360 * (runtime->fruits.amt - 1);
                spawn_catcher_fruit(&runtime->fruits, runtime->fruits.amt - 1, GetScreenWidth(), delayedY, &engine->rng);
            }
        } else if (GetScreenHeight() < runtime->fruits.points[i].posY + 100) {
            runtime->life -= 1;
            spawn_catcher_fruit(&runtime->fruits, i, GetScreenWidth(), 0, &engine->rng);

            if (runtime->life <= 0) {
                runtime->catcher.posX = GetScreenWidth() / 2 - 100;
                runtime->catcher.posY = 650;
                runtime->score = 0;
                runtime->life = 5;
                runtime->fruits.amt = 1;
                spawn_catcher_fruit(&runtime->fruits, 0, GetScreenWidth(), 0, &engine->rng);
            }
        }
    }

    if (!runtime->bad_apple_active) {
        runtime->bad_apple_timer -= delta_time;
        if (runtime->bad_apple_timer <= 0.0f) {
            int width = GetScreenWidth();
            runtime->bad_apple.posX = rnd_pcg_range(&engine->rng, 1, width - 100);
            runtime->bad_apple.posY = -100;
            runtime->bad_apple_active = true;
            runtime->bad_apple_run_timer = 0.0f;
            runtime->bad_apple_timer = (float)rnd_pcg_range(&engine->rng, 4, 9);

        }
    } else {
        runtime->bad_apple_run_timer += delta_time;

        if (runtime->bad_apple_run_timer >= runtime->bad_apple_interval) {
            runtime->bad_apple_run_timer -= runtime->bad_apple_interval;
            runtime->bad_apple.posY += 30;
        }

        Rectangle bad_apple = {(float)runtime->bad_apple.posX, (float)runtime->bad_apple.posY, 100, 100};
        if (CheckCollisionRecs(catcher, bad_apple)) {
            runtime->life -= 1;
            runtime->bad_apple_active = false;
            runtime->bad_apple.posY = -100;
            runtime->bad_apple_timer = (float)rnd_pcg_range(&engine->rng, 4, 9);
            if (runtime->life <= 0) {
                runtime->catcher.posX = GetScreenWidth() / 2 - 100;
                runtime->catcher.posY = 650;
                runtime->score = 0;
                runtime->life = 5;
                runtime->fruits.amt = 1;
                spawn_catcher_fruit(&runtime->fruits, 0, GetScreenWidth(), 0, &engine->rng);
            }
        }

        if (runtime->bad_apple.posY > GetScreenHeight()) {
            runtime->bad_apple_active = false;
        }
    }

    return MODULE_ACTION_CONTINUE;
}

static void catcher_draw(void *state, EngineContext *engine) {
    catcher_runtime *runtime = state;

    renderer_draw_texture(engine->assets, runtime->textures.background_texture, (Rectangle){30, 30, 1220, 660});
    renderer_draw_texture(engine->assets, runtime->textures.fruit_catcher_texture, (Rectangle){(float)runtime->catcher.posX, (float)runtime->catcher.posY, 180, 24});
    for (int i = 0; i < runtime->fruits.amt; i++) {
        renderer_draw_texture_region(engine->assets, runtime->textures.fruit_texture, (Rectangle){0, 0, 448, 448}, (Rectangle){(float)runtime->fruits.points[i].posX, (float)runtime->fruits.points[i].posY, 100, 100}, (Vector2){0, 0}, 0);
    }
    DrawText(TextFormat("Score: %d", runtime->score), GetScreenWidth()/2 - (MeasureText("Score: ", 35)/2)+300, 130, 35, WHITE);
    DrawText(TextFormat("Life: %d", runtime->life), GetScreenWidth()/2 - (MeasureText("Life: ", 35)/2) - 300, 130, 35, GOLD);
    DrawText("Fruit Catcher", GetScreenWidth()/2 - (MeasureText("Fruit Catcher", 35)/2), 130, 35, WHITE);
    DrawText(TextFormat("HI-SCORE: %d", runtime->current_hiscore), 40, 60, 25, GOLD);
    renderer_draw_texture_region(engine->assets, runtime->textures.bad_fruit_texture, (Rectangle){0, 0, 448, 448}, (Rectangle){runtime->bad_apple.posX, runtime->bad_apple.posY, 85, 85}, (Vector2){0, 0}, 0);
}

static void catcher_cleanup(void *state, EngineContext *engine) {
    catcher_runtime *runtime = state;

    free(runtime->fruits.points);
    resource_group_manager_destroy_group(engine->groups, runtime->textures.assets);

}

const GameModule catcher_module = {
    .state_size = sizeof(catcher_runtime),
    .init = catcher_init,
    .update = catcher_upd,
    .draw = catcher_draw,
    .cleanup = catcher_cleanup
};
