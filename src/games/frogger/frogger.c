
#include <stddef.h>
#include <stdio.h>
#include "raylib.h"
#include "games/frogger/frogger.h"
#include "games/frogger/frogger_internal.h"
#include "games/frogger/frogger_logic.h"
#include "games/frogger/frogger_render.h"
#include "engine/core/engine_context.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"

static TextureHandle frogger_load_sprite(
    frogger_runtime *runtime,
    EngineContext *ctx,
    const char *path
) {
    if (ctx != NULL && ctx->assets != NULL && runtime->asset_group.generation != 0) {
        const char *application_directory = GetApplicationDirectory();
        const char *parents[] = {"", "../", "../../"};

        // Also support executables inside bin/Debug or bin/Release.
        for (int candidate_index = -1; candidate_index < 3; candidate_index++) {
            char candidate[4096];
            int length;

            if (candidate_index < 0) {
                length = snprintf(candidate, sizeof(candidate), "%s", path);
            } else {
                if (application_directory == NULL || application_directory[0] == '\0')
                    continue;
                length = snprintf(candidate, sizeof(candidate), "%s/%s%s",
                                  application_directory, parents[candidate_index], path);
            }

            if (length < 0 || (size_t)length >= sizeof(candidate) || !FileExists(candidate))
                continue;

            TextureLoadResult loaded = asset_manager_load_texture(
                ctx->assets, runtime->asset_group, candidate);
            if (loaded.error == ASSET_ERROR_NONE)
                return loaded.handle;

            TraceLog(LOG_WARNING, "FROGGER: Texture load error %d: %s",
                     (int)loaded.error, candidate);
        }
    }

    runtime->missing_sprites++;
    if (runtime->first_missing_sprite == NULL)
        runtime->first_missing_sprite = path;
    TraceLog(LOG_WARNING, "FROGGER: Could not load %s (working directory: %s)",
             path, GetWorkingDirectory());
    return TEXTURE_HANDLE_INVALID;
}

static ModuleInitResult frogger_init(void *state, EngineContext *ctx) {
    frogger_runtime *runtime = state;
    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->asset_group = RESOURCE_GROUP_INVALID;
    runtime->sprites = (FroggerSprites){0};
    runtime->missing_sprites = 0;
    runtime->first_missing_sprite = NULL;

    // One resource group owns all Frogger textures.
    if (ctx != NULL && ctx->groups != NULL && ctx->assets != NULL)
        runtime->asset_group = resource_group_manager_create_group(ctx->groups);

    if (runtime->asset_group.generation == 0)
        TraceLog(LOG_WARNING, "FROGGER: Texture resource group is unavailable");

    runtime->sprites.sidewalk = frogger_load_sprite(runtime, ctx, "assets/frogger/sidewalk.png");
    runtime->sprites.road = frogger_load_sprite(runtime, ctx, "assets/frogger/road.png");
    runtime->sprites.water = frogger_load_sprite(runtime, ctx, "assets/frogger/water.png");
    runtime->sprites.barrier = frogger_load_sprite(runtime, ctx, "assets/frogger/barrier.png");
    runtime->sprites.plank = frogger_load_sprite(runtime, ctx, "assets/frogger/plank.png");
    runtime->sprites.motor_green = frogger_load_sprite(runtime, ctx, "assets/frogger/motor_green.png");
    runtime->sprites.tricycle_gold = frogger_load_sprite(runtime, ctx, "assets/frogger/tricycle_gold.png");
    runtime->sprites.cat = frogger_load_sprite(runtime, ctx, "assets/frogger/cat.png");
    runtime->sprites.jeepney = frogger_load_sprite(runtime, ctx, "assets/frogger/jeepney_semester.png");
    runtime->sprites.bus = frogger_load_sprite(runtime, ctx, "assets/frogger/bus_cmsc11.png");
    runtime->sprites.fishball = frogger_load_sprite(runtime, ctx, "assets/frogger/fishball.png");
    runtime->sprites.kwekkwek = frogger_load_sprite(runtime, ctx, "assets/frogger/kwekkwek.png");

    frogger_init_state(runtime, &ctx->rng);
    return MODULE_INIT_SUCCESS;
}

static ModuleActionResult frogger_update(
    void *state,
    const GameInput *input,
    float delta_time,
    EngineContext *ctx
) {
    (void)ctx;
    frogger_runtime *runtime = state;

    if (runtime == NULL || input == NULL)
        return MODULE_ACTION_QUIT;

    if (input->back)
        return MODULE_ACTION_FINISHED;

    frogger_update_logic(runtime, input, delta_time, &ctx->rng);
    return MODULE_ACTION_CONTINUE;
}

static void frogger_draw(void *state, EngineContext *ctx) {
    const frogger_runtime *runtime = state;

    if (runtime == NULL)
        return;

    frogger_render_game(runtime, ctx);
}

static void frogger_cleanup(void *state, EngineContext *ctx) {
    frogger_runtime *runtime = state;

    if (runtime == NULL)
        return;

    if (ctx != NULL && ctx->groups != NULL) {
        resource_group_manager_destroy_group(ctx->groups, runtime->asset_group);
        runtime->asset_group = RESOURCE_GROUP_INVALID;
    }
}

const GameModule frogger_module = {
    .state_size = sizeof(frogger_runtime),
    .init = frogger_init,
    .update = frogger_update,
    .draw = frogger_draw,
    .cleanup = frogger_cleanup
};
