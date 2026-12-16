#ifndef APPLICATION_H
#define APPLICATION_H

#include <stdint.h>
#include "engine/session.h"
#include "app/pause_menu.h"

enum overlay_state : uint8_t;
typedef enum overlay_state overlay_state;
typedef struct Game_Entry Game_Entry;
typedef struct EngineContext EngineContext;

typedef struct Applicaton {
    GameSession session;
    bool is_running;
    bool first_game;
    size_t frame_count;
    overlay_state current_overlay;
    PauseMenuState pause_state;
    const Game_Entry *next_game;
} Application;

typedef enum app_init_result : uint8_t {
    APP_INIT_SUCCESSFUL,
    APP_INIT_FAILED,
    APP_INIT_INVALID_ARGUMENTS
} app_init_result;

typedef enum app_run_result : uint8_t {
    APP_RUN_SUCCESSFUL,
    APP_RUN_FAILED,
    APP_RUN_INVALID_APP
} app_run_result;

app_run_result application_run(Application *app);
app_init_result application_init(Application *app, EngineContext *engine);

#endif // APPLICATION_H
