#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <stdbool.h>
#include "raylib.h"

typedef struct UIManager UIManager;

typedef enum {
    UI_TEXT_ALIGN_LEFT,
    UI_TEXT_ALIGN_CENTER,
    UI_TEXT_ALIGN_RIGHT
} UITextAlignment;

typedef struct {
    unsigned short font_size;
    Color color;
    UITextAlignment alignment;
} UITextStyle;

typedef enum {
    UI_LAYOUT_VERTICAL,
    UI_LAYOUT_HORIZONTAL
} UILayoutDirection;

typedef enum {
    UI_ALIGN_START,
    UI_ALIGN_CENTER,
    UI_ALIGN_END
} UIAlignment;

typedef struct {
    UILayoutDirection direction;

    UIAlignment align_x;
    UIAlignment align_y;

    unsigned short gap;

    float width;
    float height;

    bool has_background;
    Color background_color;

    float corner_radius;
} UIContainerStyle;

void ui_manager_begin_root(
    UIManager *ui,
    UIContainerStyle style
);

void ui_manager_begin_container(
    UIManager *ui,
    const char *id,
    UIContainerStyle style
);

void ui_manager_end_container(UIManager *ui);

void ui_manager_text(
    UIManager *ui,
    const char *text,
    UITextStyle style
);

bool ui_manager_button(
    UIManager *ui,
    const char *id,
    const char *label
);

#endif // UI_MANAGER_H
