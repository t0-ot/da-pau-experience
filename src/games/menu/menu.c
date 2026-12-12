/**
 * @file menu.c
 * @brief Main menu logic and Raylib rendering.
 */

#include <stdbool.h>
#include <stddef.h>

#include "raylib.h"

#include "games/menu/menu.h"
#include "engine/utils.h"
#include "engine/core/game_input.h"
#include "engine/core/engine_context.h"
#include "engine/ui/ui_manager.h"
#include "engine/assets/asset_manager.h"
#include "engine/resources/resource_group_manager.h"

/** @brief Window-independent title displayed by the menu. */
#define MODULE_NAME "-+ Da Pau Launching Experience +-"

/** @brief Time between repeated menu navigation inputs. */
#define MENU_INPUT_INTERVAL 0.18f

/**
 * @brief Configuration for an individual menu option.
 */
typedef struct {
    const char *text; /**< Text displayed for the menu option. */
    menu_choice_type choice; /**< Action associated with the option. */
} MenuConfig;

/**
 * @brief Static menu option definitions.
 */
static const MenuConfig MENU_REGISTRY[] = {
    { "SNAKE",     MENU_CHOICE_PLAY_SNAKE },
    { "TRON",      MENU_CHOICE_PLAY_TRON },
    { "FRUIT CATCHER",    MENU_CHOICE_PLAY_FRUITCATCHER},
    {"TAWID KALSADA", MENU_CHOICE_PLAY_FROGGER},
    { "QUIT GAME", MENU_CHOICE_QUIT }
};

/**
 * @brief Number of available options in the menu registry.
 */
#define TOTAL_MENU_ITEMS (sizeof(MENU_REGISTRY) / sizeof(MENU_REGISTRY[0]))
#define TOTAL_MENU_CHOICES (TOTAL_MENU_ITEMS + 1)

/**
 * @brief Runtime state owned by the main menu module.
 */
typedef struct {
    int highlighted_choice; /**< Index of the currently highlighted option. */

    float input_cooldown; /**< Remaining delay before another navigation input. */
    float animation_time; /**< Elapsed time of the exit animation. */
    float animation_duration; /**< Total duration of the exit animation. */

    menu_choice_type selected_choice; /**< Choice confirmed by the player. */
    bool is_animating_out; /**< Whether the menu is transitioning out. */
    menu_choice_type pending_choice;
    ResourceGroupHandle assets; /**< Group owning this session's textures. */
    TextureHandle button_default;
    TextureHandle button_hovered;
    TextureHandle contributors_button;
    TextureHandle contributors_button_hovered;
    UIButtonResult button_results[TOTAL_MENU_ITEMS];
    UIButtonResult contributors_button_result;
    bool showing_credits;
} menu_runtime;

static void menu_select_choice(
    menu_runtime *runtime,
    menu_choice_type choice
) {
    if (choice == MENU_CHOICE_NONE)
        return;

    runtime->selected_choice = choice;
    runtime->is_animating_out = true;
    runtime->animation_time = 0.0f;
}

/**
 * @brief Initializes the menu runtime state.
 *
 * @param state Pointer to allocated menu runtime memory.
 * @param engine Shared engine services (unused by the menu).
 * @return MODULE_INIT_SUCCESS when the menu state is initialized.
 */
static ModuleInitResult menu_init(void *state, EngineContext *engine) {
    menu_runtime *runtime = state;

    if (runtime == NULL)
        return MODULE_INIT_ERROR_STATE_DATA;

    runtime->highlighted_choice = 0;
    runtime->selected_choice = MENU_CHOICE_NONE;

    runtime->input_cooldown = 0.0f;
    runtime->animation_time = 0.0f;
    runtime->animation_duration = 0.65f;

    runtime->is_animating_out = false;
    runtime->assets = resource_group_manager_create_group(engine->groups);

    runtime->button_default = asset_manager_load_texture(engine->assets, runtime->assets, "assets/button1.png").handle;

    runtime->button_hovered = asset_manager_load_texture(engine->assets, runtime->assets, "assets/button2.png").handle;

    runtime->contributors_button = asset_manager_load_texture(engine->assets, runtime->assets, "assets/contributton1.png").handle;
    runtime->contributors_button_hovered = asset_manager_load_texture(engine->assets, runtime->assets, "assets/contributton2.png").handle;
    runtime->showing_credits = false;
    runtime->contributors_button_result = (UIButtonResult){0};
    for (size_t i = 0; i < TOTAL_MENU_ITEMS; i++) {
        runtime->button_results[i] = (UIButtonResult){0};
    }

    return MODULE_INIT_SUCCESS;
}

/**
 * @brief Updates menu navigation and selection.
 *
 * @param state Pointer to menu runtime state.
 * @param input Current frame's input snapshot.
 * @param delta_time Time elapsed since the previous frame.
 * @param engine Shared engine services (unused by the menu).
 * @return MODULE_FINISHED when an option is selected; otherwise MODULE_CONTINUE.
 */
static ModuleActionResult menu_update(
    void *state,
    const GameInput *input,
    float delta_time,
    EngineContext *engine
) {
    menu_runtime *runtime = state;

    if (runtime == NULL || input == NULL)
        return MODULE_ACTION_QUIT;

    if (runtime->is_animating_out) {
        runtime->animation_time += delta_time;

        if (runtime->animation_time >= runtime->animation_duration)
            return MODULE_ACTION_FINISHED;

        return MODULE_ACTION_CONTINUE;
    }
    // Process mouse interactions from the previous frame.
    for (size_t i = 0; i < TOTAL_MENU_ITEMS; i++) {
        UIButtonResult result = runtime->button_results[i];

        if (result.hovered) {
            runtime->highlighted_choice = (int)i;
        }

        if (result.clicked) {
            menu_select_choice(runtime, MENU_REGISTRY[i].choice);
            return MODULE_ACTION_CONTINUE;
        }
    }
    if (runtime->contributors_button_result.hovered) {
        runtime->highlighted_choice = (int)TOTAL_MENU_ITEMS;
    }

    if (runtime->contributors_button_result.clicked) {
        runtime->contributors_button_result = (UIButtonResult){0};
        runtime->showing_credits = true;
        return MODULE_ACTION_CONTINUE;
    }

    if (runtime->input_cooldown > 0.0f)
        runtime->input_cooldown -= delta_time;

    if (runtime->input_cooldown <= 0.0f) {
        if (input->up_pressed) {
            runtime->highlighted_choice--;

            if (runtime->highlighted_choice < 0)
                runtime->highlighted_choice = (int)TOTAL_MENU_CHOICES - 1;

            runtime->input_cooldown = MENU_INPUT_INTERVAL;
        }
        else if (input->down_pressed) {
            runtime->highlighted_choice++;

            if (runtime->highlighted_choice >= (int)TOTAL_MENU_CHOICES)
                runtime->highlighted_choice = 0;

            runtime->input_cooldown = MENU_INPUT_INTERVAL;
        }
    }
    /* Handle the credits screen. */
    if (runtime->showing_credits) {
        if (input->confirm)
            runtime->showing_credits = false;

        return MODULE_ACTION_CONTINUE;
    }

    /* Open credits when the Contributors button is clicked. */
    if (runtime->contributors_button_result.clicked) {
        runtime->contributors_button_result = (UIButtonResult){0};
        runtime->showing_credits = true;

        return MODULE_ACTION_CONTINUE;
    }
    if (input->confirm) {
        if (runtime->highlighted_choice == (int)TOTAL_MENU_ITEMS) {
            runtime->showing_credits = true;
        }
        else {
            menu_select_choice(
                runtime,
                MENU_REGISTRY[runtime->highlighted_choice].choice
            );
        }
    }

    return MODULE_ACTION_CONTINUE;
}

/**
 * @brief Draws the menu using Raylib.
 *
 * @param state Pointer to menu runtime state.
 * @param engine Shared engine services (unused by menu drawing).
 */
static void menu_draw(void *state, EngineContext *engine) {
    menu_runtime *runtime = state;

    if (runtime == NULL)
        return;

    const int screen_height = GetScreenHeight();
    const char *title = MODULE_NAME;
    const int title_size = 48;

    float title_width = MeasureTextEx(GetFontDefault(), title, (float)title_size,1.0f).x;

    float underline_width = title_width;

    if (runtime->is_animating_out) {
        underline_width += ease(runtime->animation_time, 0.0f, 100.0f, runtime->animation_duration);
    }

    Color pink = { 255, 105, 180, 255 };
    Color gold = { 255, 215, 0, 255 };
    Color OFF_WHITE = { 245, 230, 238, 255 };

    //make da root container
    ui_manager_begin_root(engine->ui, (UIContainerStyle){
        .direction = UI_LAYOUT_VERTICAL,
        .align_x = UI_ALIGN_CENTER,
        .align_y = UI_ALIGN_CENTER,
        .gap = 40
    });

    //start a clay container something like that HHAHAHA
    ui_manager_begin_container(engine->ui, "TitleGroup", (UIContainerStyle){
        .direction = UI_LAYOUT_VERTICAL,
        .align_x = UI_ALIGN_CENTER,
        .align_y = UI_ALIGN_CENTER,
        .gap = 8
    });


    ui_manager_text(engine->ui, title, (UITextStyle){
        .font_size = 48,
        .color = pink,
        .alignment = UI_TEXT_ALIGN_CENTER
    });

    /* Draw a small decorative underline. */
    ui_manager_begin_container(engine->ui, "TitleUnderline",
        (UIContainerStyle){
            .width = underline_width,
            .height = 3,
            .has_background = true,
            .background_color = gold
        }
    );

    ui_manager_end_container(engine->ui); //Container ender for TitleUnderline

    ui_manager_end_container(engine->ui); //Container ender for TitleGroup

    if (runtime->showing_credits) {
        ui_manager_begin_container(engine->ui, "CreditsViewPort",
            (UIContainerStyle){
                .direction = UI_LAYOUT_HORIZONTAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/1.5)
            }
        );
        ui_manager_begin_container(engine->ui, "left side panel",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/4),
                .gap = 10
            }
        );
        ui_manager_begin_container(engine->ui, "Contributors Container",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/4)
            }
        );
        ui_manager_text(engine->ui, "Contributors",
            (UITextStyle){
                .font_size = 24,
                .color = gold,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_begin_container(engine->ui, "Contrib list",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/4),
                .padding = (UIPaddingInfo){
                        .left = 25,
                        .right = 10,
                        .top = 10,
                        .bottom = 10
                },
                .gap = 5
            }
        );
        ui_manager_text(engine->ui, "@t0-ot",
            (UITextStyle){
                .font_size = 20,
                .color = pink,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_text(engine->ui, "@moominnnn213",
            (UITextStyle){
                .font_size = 20,
                .color = pink,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_text(engine->ui, "@davidrogeliocmartinez-sudo",
            (UITextStyle){
                .font_size = 20,
                .color = pink,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_end_container(engine->ui);
        ui_manager_end_container(engine->ui);

        ui_manager_begin_container(engine->ui, "Special Thanks Container",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/4),
            }
        );
        ui_manager_text(engine->ui, "Special Thanks",
            (UITextStyle){
                .font_size = 24,
                .color = gold,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_begin_container(engine->ui, "Thanks list",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_x = UI_ALIGN_START,
                .align_y = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/4),
                .padding = (UIPaddingInfo){
                        .left = 25,
                        .right = 10,
                        .top = 10,
                        .bottom = 10
                    },
                .gap = 5
            }
        );
        ui_manager_text(engine->ui, "@sephtis101",
            (UITextStyle){
                .font_size = 20,
                .color = pink,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_text(engine->ui, "@zzekwz",
            (UITextStyle){
                .font_size = 20,
                .color = pink,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_end_container(engine->ui); //Container ender for Thank list
        ui_manager_end_container(engine->ui); //Container ender for Special Thanks Container
        ui_manager_end_container(engine->ui); //Container ender for Left Panel

        ui_manager_begin_container(engine->ui, "Right Panel",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_y = UI_ALIGN_START,
                .align_x = UI_ALIGN_START,
                .width = (float)(GetScreenWidth()/1.75) - (float)(GetScreenWidth()/5),
                .gap = 15
            }
        );
        ui_manager_text(engine->ui, "Assets",
            (UITextStyle){
                .font_size = 24,
                .color = gold,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
        ui_manager_begin_container(engine->ui, "Right Table",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_HORIZONTAL,
                .align_y = UI_ALIGN_START,
                .align_x = UI_ALIGN_CENTER,
                .width = (float)(GetScreenWidth()/1.75) - (float)(GetScreenWidth()/6),
                .height = (float)(GetScreenHeight()/2),
                .has_background = true,
                .background_color = (Color){30, 30, 30, 255},
                .padding = (UIPaddingInfo){
                    .left = 15,
                    .right = 15,
                    .top = 0,
                    .bottom = 15
                }
            }
        );

        ui_manager_begin_container(engine->ui, "AssetNameColumn",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_y = UI_ALIGN_START,
                .align_x = UI_ALIGN_START,
                .width = (float)((float)(GetScreenWidth()/1.75) - (float)(GetScreenWidth()/6))/2,
                .height = (float)(GetScreenHeight()/2) / 9,
                .has_background = true,
                .background_color = (Color){50, 50, 50, 255},
                .gap = 20,
                .padding = (UIPaddingInfo) {
                    .left = 15,
                    .top = 15,
                    .bottom = 15,
                    .right = 15
                }
            }
        );
        ui_manager_text(engine->ui, "Asset/Package Name",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = (Color){106, 190, 48, 255},
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Raylib",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Clay (clay.h)",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Explosion Anim Pack",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Win and lose Melodies",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Apple bite",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Fruit Catcher All Assets",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Tawid Kalsada All Assets",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_text(engine->ui, "Snake Apple Texture",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_LEFT
            }
        );
        ui_manager_end_container(engine->ui);
        ui_manager_begin_container(engine->ui, "Creator/SourceColumn",
            (UIContainerStyle) {
                .direction = UI_LAYOUT_VERTICAL,
                .align_y = UI_ALIGN_START,
                .align_x = UI_ALIGN_END,
                .width = (float)((float)(GetScreenWidth()/1.75) - (float)(GetScreenWidth()/6))/2,
                .height = (float)(GetScreenHeight()/2) / 9,
                .has_background = true,
                .background_color = (Color){50, 50, 50, 255},
                .gap = 20,
                .padding = (UIPaddingInfo) {
                    .left = 15,
                    .top = 15,
                    .bottom = 15,
                    .right = 15
                }
            }
        );
        ui_manager_text(engine->ui, "Creator/Source",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = (Color){106, 190, 48, 255},
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Ramon Santamaria",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Nic Barker",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Ansimuz",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Vircon32",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "Squarebun",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "@moominnnn213",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "@moominnnn213",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_text(engine->ui, "@moominnnn213",
            (UITextStyle){
                .font_size = (float)(GetScreenHeight()/2) / 20,
                .color = OFF_WHITE,
                .alignment = UI_TEXT_ALIGN_RIGHT
            }
        );
        ui_manager_end_container(engine->ui);

        ui_manager_end_container(engine->ui); //Container ender for Right Table
        ui_manager_end_container(engine->ui); //Container ender for Right Panel

        ui_manager_end_container(engine->ui); //Container ender for CreditsViewPort

        ui_manager_text(engine->ui, "Press ENTER to return",
            (UITextStyle){
                .font_size = 16,
                .color = GRAY,
                .alignment = UI_TEXT_ALIGN_CENTER
            }
        );
    }
    else if (!runtime->is_animating_out) {

        UIButtonStyle style = ui_manager_default_button_style();
        style.height = 60;

        style.hover_texture = runtime->button_hovered;
        style.texture = runtime->button_default;
        style.pressed_texture = runtime->button_hovered;

        ui_manager_begin_container(engine->ui, "OptionGroup", (UIContainerStyle){
            .direction = UI_LAYOUT_VERTICAL,
            .align_x = UI_ALIGN_CENTER,
            .align_y = UI_ALIGN_CENTER,
            .gap = 12,
            .width = 350
        });

        /* Draw every menu option except Quit Game. */
        for (size_t i = 0; i < TOTAL_MENU_ITEMS - 1; i++) {
            style.width = 350;
            style.focused = ((int)i == runtime->highlighted_choice);

            runtime->button_results[i] = ui_manager_button(
                engine->ui,
                MENU_REGISTRY[i].text,
                MENU_REGISTRY[i].text,
                style
            );
        }

        /* Put Quit Game and Contributors on the same row. */
        ui_manager_begin_container(engine->ui, "BottomMenuRow", (UIContainerStyle){
            .direction = UI_LAYOUT_HORIZONTAL,
            .align_x = UI_ALIGN_START,
            .align_y = UI_ALIGN_CENTER,
            .gap = 10,
            .width = 350,
            .height = 60
        });

        /* Quit Game */
        style.width = 280;
        style.focused = ((int)(TOTAL_MENU_ITEMS - 1) == runtime->highlighted_choice);

        runtime->button_results[TOTAL_MENU_ITEMS - 1] = ui_manager_button(
            engine->ui,
            MENU_REGISTRY[TOTAL_MENU_ITEMS - 1].text,
            MENU_REGISTRY[TOTAL_MENU_ITEMS - 1].text,
            style
        );

        /* Contributors */
        UIButtonStyle contribstyle = ui_manager_default_button_style();
        contribstyle.width = 60;
        contribstyle.height = 60;
        contribstyle.hover_texture = runtime->contributors_button_hovered;
        contribstyle.texture = runtime->contributors_button;
        contribstyle.pressed_texture = runtime->contributors_button_hovered;
        contribstyle.focused = runtime->highlighted_choice == (int)TOTAL_MENU_ITEMS;
        runtime->contributors_button_result = ui_manager_button(
            engine->ui,
            "contributors",
            " ",
            contribstyle
        );

        ui_manager_end_container(engine->ui);
        ui_manager_end_container(engine->ui);

        DrawText("Use UP/DOWN to navigate and ENTER to select", 40, screen_height - 50, 16, GRAY );
    }
    ui_manager_end_container(engine->ui);
}

static void menu_cleanup(void *state, EngineContext *engine) {
    const menu_runtime *runtime = state;

    if (runtime == NULL)
        return;

    resource_group_manager_destroy_group(engine->groups, runtime->assets);
}

/** @brief Returns the menu choice saved before the menu module finished. */
menu_choice_type menu_get_exit_choice(const void *state) {
    if (state == NULL)
        return MENU_CHOICE_NONE;

    const menu_runtime *runtime = state;
    return runtime->selected_choice;
}

/**
 * @brief Main menu module definition.
 */
const GameModule menu_module = {
    .state_size = sizeof(menu_runtime),
    .init = menu_init,
    .update = menu_update,
    .cleanup = menu_cleanup,
    .draw = menu_draw,
};
