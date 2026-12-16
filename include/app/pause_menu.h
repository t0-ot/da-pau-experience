#ifndef PAUSE_MENU_H
#define PAUSE_MENU_H

#include <stddef.h>
#include "engine/core/game_input.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"

typedef struct EngineContext EngineContext;
typedef struct UIManager UIManager;

typedef struct {
    ResourceGroupHandle assets;

    TextureHandle button_hover;
    TextureHandle button_default;
} app_resources;

typedef struct {
    app_resources resources;
    size_t focused_item;
} PauseMenuState;

typedef enum {
    PAUSE_MENU_ACTION_NONE,
    PAUSE_MENU_ACTION_RESUME,
    PAUSE_MENU_ACTION_RETURN_TO_MENU
} PauseMenuAction;

void app_pause_menu_init(PauseMenuState *state, EngineContext *engine);
PauseMenuAction app_pause_menu_update(
    PauseMenuState *state,
    const GameInput *input
);
PauseMenuAction app_render_pause_menu(
    PauseMenuState *state,
    UIManager *ui
);

#endif // PAUSE_MENU_H
