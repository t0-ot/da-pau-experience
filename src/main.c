/**
 * @file main.c
 * @brief Application entry point and engine initialization.
 */

#define  RND_IMPLEMENTATION
#include "rnd.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "engine/session.h"
#include "engine/core/engine_context.h"
#include "engine/renderer/renderer.h"
#include "engine/audio/audio_device.h"
#include "engine/input/input.h"
#include "engine/resources/resource_group_manager_internal.h"
#include "engine/assets/asset_manager_internal.h"
#include "engine/audio/audio_manager_internal.h"
#include "engine/ui/ui_manager_internal.h"
#include "app/game_registry.h"

static uint32_t mix_seed(uint32_t x) {
    x += 0x9e3779b9u;
    x = (x ^ (x >> 16)) * 0x85ebca6bu;
    x = (x ^ (x >> 13)) * 0xc2b2ae35u;
    return x ^ (x >> 16);
}

/**
 * @brief Application entry point.
 *
 * Initializes the random number generator, graphics window,
 * input subsystem, and game session. Runs the game module
 * lifecycle until the application exits.
 *
 * @return EXIT_SUCCESS if the application terminates normally,
 * otherwise EXIT_FAILURE if initialization fails.
 */
int main(void) {
    RND_U32 seed = (RND_U32)time(NULL);
    srand((unsigned int)time(NULL));
    bool first_game_start = true;
    bool application_failed = false;

    /* Initialize the graphics window. */
    if (!renderer_init(1280, 720, "Da Pau Launching Experience"))
        return EXIT_FAILURE;

    /* Create engine services. */
    ResourceGroupManager *groups = resource_group_manager_create();

    if (groups == NULL) {
        renderer_close();
        return EXIT_FAILURE;
    }

    if (!audio_device_init()) {
        resource_group_manager_destroy(groups);
        renderer_close();
        return EXIT_FAILURE;
    }
    /* Create the audio manager. */
    AudioManager *audio = audio_manager_create(groups);

    if (audio == NULL) {
        audio_device_close();
        resource_group_manager_destroy(groups);
        renderer_close();
        return EXIT_FAILURE;
    }

    /* Create the asset manager */
    AssetManager *assets = asset_manager_create(groups);

    if (assets == NULL) {
        audio_manager_destroy(audio);
        audio_device_close();
        resource_group_manager_destroy(groups);
        renderer_close();
        return EXIT_FAILURE;
    }

    UIManager *ui = ui_manager_create(assets);

    if (ui == NULL) {
        audio_manager_destroy(audio);
        audio_device_close();
        asset_manager_destroy(assets);
        resource_group_manager_destroy(groups);
        renderer_close();
        return EXIT_FAILURE;
    }

    /* Assemble the engine context. */
    EngineContext engine = {
        .assets = assets,
        .audio = audio,
        .groups = groups,
        .ui = ui
    };

    rnd_pcg_seed(&engine.rng, seed);

    /* Initialize centralized input handling. */
    input_init();

    /* Initialize the game session. */
    GameSession session;

    session_init(&session, &engine);

    /* Begin with the main menu. */
    const Game_Entry *next_game = game_registry_fetch_menu();

    while (session.is_running) {
        if (next_game == NULL)
            break;

        SessionResult result = session_set_module(&session, next_game->module);

        if (result != SESSION_SUCCESS) {
            session_print_error(result);
            application_failed = true;
            session.is_running = false;
            break;
        }

        ModuleActionResult action = session_run(&session);

        switch (action) {
            case MODULE_ACTION_FINISHED:
                //reseed before first game begins
                if (first_game_start) {
                    seed = mix_seed(mix_seed((RND_U32)time(NULL)) ^ (RND_U32)session.frame_count);

                    rnd_pcg_seed(&engine.rng, seed);
                    first_game_start = false;
                }
                next_game = game_registry_get_next(session.current_module, session.current_state);
                break;
            case MODULE_ACTION_QUIT:
                session.is_running = 0;
                break;
            default:
                session.is_running = 0;
                application_failed = true;
                module_print_action_error(action);
        }

    }

    /* Release session and graphics resources. */
    session_cleanup(&session);
    audio_manager_destroy(audio);
    ui_manager_destroy(ui);
    asset_manager_destroy(assets);
    resource_group_manager_destroy(groups);

    audio_device_close();
    renderer_close();

    return application_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
