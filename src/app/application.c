#include "app/application.h"
#include "app/pause_menu.h"
#include "engine/input/input.h"
#include "engine/core/game_module.h"
#include "engine/renderer/renderer.h"
#include "engine/core/engine_context.h"
#include "../engine/audio/audio_manager_internal.h"
#include "../engine/ui/ui_manager_internal.h"
#include "app/game_registry.h"
#include "engine/session.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "rnd.h"

typedef enum overlay_state : uint8_t {
    APP_OVERLAY_NONE,
    APP_OVERLAY_PAUSE,
    APP_OVERLAY_SETTINGS
} overlay_state;

static uint32_t mix_seed(uint32_t x) {
    x += 0x9e3779b9u;
    x = (x ^ (x >> 16)) * 0x85ebca6bu;
    x = (x ^ (x >> 13)) * 0xc2b2ae35u;
    return x ^ (x >> 16);
}

static void application_handle_pause_menu_action(
    Application *app,
    PauseMenuAction action
) {
    switch (action) {
        case PAUSE_MENU_ACTION_RESUME:
            app->current_overlay = APP_OVERLAY_NONE;
            audio_manager_set_paused(app->session.engine->audio, false);
            break;

        case PAUSE_MENU_ACTION_RETURN_TO_MENU:
            app->current_overlay = APP_OVERLAY_NONE;
            audio_manager_set_paused(app->session.engine->audio, false);
            app->next_game = game_registry_fetch_menu();
            break;

        case PAUSE_MENU_ACTION_NONE:
            break;
    }
}

app_init_result application_init(Application *app, EngineContext *engine) {
    if (app == NULL || engine == NULL)
        return APP_INIT_INVALID_ARGUMENTS;

    session_init(&app->session, engine);

    app->frame_count = 0;
    app->is_running = true;
    app->first_game = true;
    app->current_overlay = APP_OVERLAY_NONE;
    app_pause_menu_init(&app->pause_state, engine);

    /* Begin with the main menu. */
    app->next_game = game_registry_fetch_menu();
    if (app->next_game == NULL)
        return APP_INIT_FAILED;

    return APP_INIT_SUCCESSFUL;
}

app_run_result application_run(Application *app) {
    if (app == NULL)
        return APP_RUN_INVALID_APP;
    while (app->is_running && !renderer_should_close()) {
        if (app->next_game == NULL)
            break;

        if (app->next_game->module != app->session.current_module) {
            SessionResult result = session_set_module(&app->session, app->next_game->module);

            if (result != SESSION_SUCCESS) {
                session_print_error(result);
                return APP_RUN_FAILED;
            }
        }


        GameInput input = input_poll();

        if (input.quit) {
            app->is_running = false;
            return APP_RUN_SUCCESSFUL;
        }
        if (input.pause && app->session.current_module != game_registry_fetch_menu()->module) {
            bool should_pause = app->current_overlay != APP_OVERLAY_PAUSE;
            if (should_pause)
                app->current_overlay = APP_OVERLAY_PAUSE;
            else
                app->current_overlay = APP_OVERLAY_NONE;
            audio_manager_set_paused(app->session.engine->audio, should_pause);
        }
        float delta_time = renderer_get_delta_time();
        if (delta_time > 0.05f) delta_time = 0.05f;

        //Update engine audio stream
        audio_manager_update(app->session.engine->audio);

        PauseMenuAction pause_menu_action = PAUSE_MENU_ACTION_NONE;
        if (app->current_overlay == APP_OVERLAY_PAUSE)
            pause_menu_action = app_pause_menu_update(&app->pause_state, &input);

        if (app->current_overlay == APP_OVERLAY_NONE) {
            ModuleActionResult action = session_update(&app->session, &input, delta_time);
            switch (action) {
                case MODULE_ACTION_CONTINUE:
                    break;
                case MODULE_ACTION_FINISHED:
                    //reseed before first game begins
                    if (app->first_game) {
                        RND_U32 seed = mix_seed(mix_seed((RND_U32)time(NULL)) ^ (RND_U32)app->frame_count);

                        rnd_pcg_seed(&app->session.engine->rng, seed);
                        app->first_game = false;
                    }
                    app->next_game = game_registry_get_next(app->session.current_module, app->session.current_state);
                    break;
                case MODULE_ACTION_QUIT:
                    app->is_running = false;
                    return APP_RUN_SUCCESSFUL;
                    break;
                default:
                    app->is_running = false;
                    module_print_action_error(action);
                    return APP_RUN_FAILED;
            }
        }

        renderer_begin_frame();

        /* Begin the UI layout for this frame. */
        ui_manager_begin_frame(app->session.engine->ui, &input, delta_time, app->frame_count);

        ui_manager_set_interactions_enabled(
            app->session.engine->ui,
            app->current_overlay == APP_OVERLAY_NONE
        );
        session_draw(&app->session);

        if (app->current_overlay != APP_OVERLAY_NONE)
            ui_manager_set_interactions_enabled(app->session.engine->ui, true);

        if (app->current_overlay == APP_OVERLAY_PAUSE) {
            PauseMenuAction draw_action = app_render_pause_menu(
                &app->pause_state,
                app->session.engine->ui
            );
            if (draw_action != PAUSE_MENU_ACTION_NONE)
                pause_menu_action = draw_action;
        }

        /* Finalize and render the UI. */
        ui_manager_end_frame(app->session.engine->ui);
        ui_manager_draw(app->session.engine->ui);

        renderer_end_frame();

        app->frame_count++;
        application_handle_pause_menu_action(app, pause_menu_action);

        if (renderer_should_close())
            app->is_running = false;
    }
    app->is_running = false;
    return APP_RUN_SUCCESSFUL;
}
