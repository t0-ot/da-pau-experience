#include "app/pause_menu.h"
#include "raylib.h"
#include "engine/ui/ui_manager.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/core/engine_context.h"

#define MODULE_NAME "-+ Da Pau Launching Experience *-"
#define PAUSE_MENU_ITEM_COUNT 2

void app_pause_menu_init(PauseMenuState *state, EngineContext *engine) {
    if (state == NULL)
        return;

    state->resources.assets = resource_group_manager_create_group(engine->groups);
    state->resources.button_default = asset_manager_load_texture(engine->assets, state->resources.assets, "assets/button1.png").handle;
    state->resources.button_hover = asset_manager_load_texture(engine->assets, state->resources.assets, "assets/button2.png").handle;
    state->focused_item = 0;

}

PauseMenuAction app_pause_menu_update(
    PauseMenuState *state,
    const GameInput *input
) {
    if (state == NULL || input == NULL)
        return PAUSE_MENU_ACTION_NONE;

    if (input->up_pressed) {
        state->focused_item = (state->focused_item + PAUSE_MENU_ITEM_COUNT - 1)
            % PAUSE_MENU_ITEM_COUNT;
    } else if (input->down_pressed) {
        state->focused_item = (state->focused_item + 1)
            % PAUSE_MENU_ITEM_COUNT;
    }

    if (!input->confirm)
        return PAUSE_MENU_ACTION_NONE;

    return state->focused_item == 0
        ? PAUSE_MENU_ACTION_RESUME
        : PAUSE_MENU_ACTION_RETURN_TO_MENU;
}

PauseMenuAction app_render_pause_menu(PauseMenuState *state, UIManager *ui) {
    if (state == NULL || ui == NULL)
        return PAUSE_MENU_ACTION_NONE;

    ui_manager_begin_overlay_root(ui, "PauseMenuRoot", (UIContainerStyle) {
            .direction = UI_LAYOUT_VERTICAL,
            .align_x = UI_ALIGN_CENTER,
            .align_y = UI_ALIGN_CENTER,
            .gap = 15,
            .has_background = true,
            .background_color = { 0, 0, 0, 160 }
        }
    );

    const char *title = MODULE_NAME;
    const int title_size = 48;

    float title_width = MeasureTextEx(GetFontDefault(), title, (float)title_size,1.0f).x;

    float underline_width = title_width;
    //start a clay container something like that HHAHAHA
    ui_manager_begin_container(ui, "TitleGroup", (UIContainerStyle){
        .direction = UI_LAYOUT_VERTICAL,
        .align_x = UI_ALIGN_CENTER,
        .align_y = UI_ALIGN_CENTER,
        .gap = 8
    });


    ui_manager_text(ui, title, (UITextStyle){
        .font_size = 48,
        .color = PINK,
        .alignment = UI_TEXT_ALIGN_CENTER
    });

    /* Draw a small decorative underline. */
    ui_manager_begin_container(ui, "TitleUnderline",
        (UIContainerStyle){
            .width = underline_width,
            .height = 3,
            .has_background = true,
            .background_color = GOLD
        }
    );

    ui_manager_end_container(ui); //Container ender for TitleUnderline

    ui_manager_end_container(ui); //Container ender for TitleGroup

    UIButtonStyle button_style = ui_manager_default_button_style();
    button_style.width = 280;
    button_style.height = 60;
    button_style.hover_texture = state->resources.button_hover;
    button_style.pressed_texture = state->resources.button_hover;
    button_style.texture = state->resources.button_default;
    button_style.focused = state->focused_item == 0;
    UIButtonResult resume_result = ui_manager_button(
        ui,
        "PauseResumeButton",
        "RESUME",
        button_style
    );
    if (resume_result.hovered)
        state->focused_item = 0;

    button_style.focused = state->focused_item == 1;
    UIButtonResult menu_result = ui_manager_button(
        ui,
        "PauseReturnToMenuButton",
        "RETURN TO MENU",
        button_style
    );
    if (menu_result.hovered)
        state->focused_item = 1;

    ui_manager_end_container(ui); //Container ender for PauseMenuRoot

    if (resume_result.clicked)
        return PAUSE_MENU_ACTION_RESUME;
    if (menu_result.clicked)
        return PAUSE_MENU_ACTION_RETURN_TO_MENU;

    return PAUSE_MENU_ACTION_NONE;
}
