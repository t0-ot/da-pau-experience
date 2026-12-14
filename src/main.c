/**
 * @file main.c
 * @brief Application entry point and engine initialization.
 */

#define  RND_IMPLEMENTATION
#include "rnd.h"

#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "app/application.h"
#include "engine/core/engine_context.h"
#include "engine/renderer/renderer.h"
#include "engine/audio/audio_device.h"
#include "engine/input/input.h"
#include "engine/resources/resource_group_manager_internal.h"
#include "engine/assets/asset_manager_internal.h"
#include "engine/audio/audio_manager_internal.h"
#include "engine/ui/ui_manager_internal.h"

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

    /* Initialize the app. */
    Application app;
    application_failed = (application_init(&app, &engine) != APP_INIT_SUCCESSFUL) ? true : false;
    if (!application_failed)
        application_failed = (application_run(&app) != APP_RUN_SUCCESSFUL) ? true : false;

    /* Release session and graphics resources. */
    session_cleanup(&app.session);
    audio_manager_destroy(audio);
    ui_manager_destroy(ui);
    asset_manager_destroy(assets);
    resource_group_manager_destroy(groups);

    audio_device_close();
    renderer_close();

    return application_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
