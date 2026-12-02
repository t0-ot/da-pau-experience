/**
 * @file frogger.c
 * @brief Main module entry points, ResourceGroup lifecycle, and GameModule vtable for Frogger.
 */

#include <stddef.h>
#include "games/frogger/frogger.h"
#include "games/frogger/frogger_internal.h"
#include "games/frogger/frogger_logic.h"
#include "games/frogger/frogger_render.h"
#include "engine/core/engine_context.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"
#include "engine/animation/animation.h"

static animation_clip hop_clip;
static bool hop_clip_ready = false;

/**
 * @brief Initializes Frogger resources and gameplay state.
 * @param state Allocated Frogger runtime state.
 * @param ctx Shared engine services.
 * @return MODULE_INIT_SUCCESS after state setup, or a state-data error.
 */
static ModuleInitResult frogger_init(void *state, EngineContext *ctx) {
    frogger_runtime *runtime = state;

    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->asset_group = RESOURCE_GROUP_INVALID;
    runtime->player_tex = TEXTURE_HANDLE_INVALID;
    runtime->vehicle_tex = TEXTURE_HANDLE_INVALID;
    runtime->has_player_sprite = false;
    runtime->has_vehicle_sprite = false;

    if (ctx != NULL && ctx->groups != NULL && ctx->assets != NULL) {
        runtime->asset_group = resource_group_manager_create_group(ctx->groups);

        TextureLoadResult p_res = asset_manager_load_texture(
            ctx->assets,
            runtime->asset_group,
            "assets/frogger/player.png"
        );
        if (p_res.error == ASSET_ERROR_NONE) {
            runtime->player_tex = p_res.handle;
            runtime->has_player_sprite = true;
        }

        TextureLoadResult v_res = asset_manager_load_texture(
            ctx->assets,
            runtime->asset_group,
            "assets/frogger/vehicles.png"
        );
        if (v_res.error == ASSET_ERROR_NONE) {
            runtime->vehicle_tex = v_res.handle;
            runtime->has_vehicle_sprite = true;
        }
    }

    //initialize frog hopping animation
    if (!hop_clip_ready) {
        if (animation_clip_init(&hop_clip, 0, 0, 2, 2, 1, 32, 32, 0.22f, ANIMATION_LOOP) != ANIM_CLIP_SUCCESSFUL_INIT)
            return MODULE_INIT_ERROR_INITIALIZATION;
        hop_clip_ready = true;
    }
    animation_player_init(&runtime->hop_anim, &hop_clip);

    frogger_init_state(runtime);
    return MODULE_INIT_SUCCESS;
}

/**
 * @brief Processes one Frogger update step.
 * @param state Frogger runtime state.
 * @param input Input snapshot for this frame.
 * @param delta_time Elapsed frame time in seconds.
 * @param ctx Shared engine services (unused by the update logic).
 * @return Continue, finish, or quit action for the session.
 */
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

    frogger_update_logic(runtime, input, delta_time);
    return MODULE_ACTION_CONTINUE;
}

/**
 * @brief Draws the active Frogger scene.
 * @param state Frogger runtime state to render.
 * @param ctx Shared engine services (unused by the renderer).
 */
static void frogger_draw(void *state, EngineContext *ctx) {
    (void)ctx;
    const frogger_runtime *runtime = state;

    if (runtime == NULL)
        return;

    frogger_render_game(runtime);
}

/**
 * @brief Releases resources owned by the Frogger runtime state.
 * @param state Frogger runtime state being released.
 * @param ctx Shared engine services used to destroy its resource group.
 */
static void frogger_cleanup(void *state, EngineContext *ctx) {
    frogger_runtime *runtime = state;

    if (runtime == NULL)
        return;

    if (ctx != NULL && ctx->groups != NULL) {
        resource_group_manager_destroy_group(ctx->groups, runtime->asset_group);
        runtime->asset_group = RESOURCE_GROUP_INVALID;
    }
}

/** @brief Lifecycle callbacks and state size for the Frogger game. */
const GameModule frogger_module = {
    .state_size = sizeof(frogger_runtime),
    .init = frogger_init,
    .update = frogger_update,
    .draw = frogger_draw,
    .cleanup = frogger_cleanup
};
