#include "app/pause_menu.h"
#include "raylib.h"
#include "engine/ui/ui_manager.h"

#define MODULE_NAME "-+ Da Pau Launching Experience *-"

void app_render_pause_menu(const UIManager *ui) {
    ui_manager_begin_overlay_root(ui, "PauseMenuRoot", (UIContainerStyle) {
            .direction = UI_LAYOUT_VERTICAL,
            .align_x = UI_ALIGN_CENTER,
            .align_y = UI_ALIGN_CENTER,
            .gap = 40,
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

    ui_manager_end_container(ui); //Container ender for PauseMenuRoot
}
