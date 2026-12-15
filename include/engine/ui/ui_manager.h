#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <stdbool.h>
#include "raylib.h"

#include "engine/assets/texture.h"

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
    float width;
    float height;
    bool preserve_aspect_ratio;
} UITextureStyle;

typedef struct {
    Rectangle source;

    float width;
    float height;

    bool preserve_aspect_ratio;
} UITextureRegionStyle;

typedef struct {
    // Dimensions
    float width;
    float height;

    // Background colors
    Color color;
    Color hover_color;
    Color pressed_color;

    // Background textures
    TextureHandle texture;
    TextureHandle hover_texture;
    TextureHandle pressed_texture;

    // Text
    Color text_color;
    unsigned short font_size;

    // Appearance
    float corner_radius;
    bool focused;
} UIButtonStyle;

typedef struct {
    bool hovered;
    bool clicked;

    bool hover_started;
    bool hover_ended;
} UIButtonResult;

typedef struct {
    unsigned short left;
    unsigned short right;
    unsigned short top;
    unsigned short bottom;
} UIPaddingInfo;

typedef struct {
    UILayoutDirection direction;

    UIAlignment align_x;
    UIAlignment align_y;

    unsigned short gap;
    UIPaddingInfo padding;

    float width;
    float height;

    bool has_background;
    Color background_color;

    bool has_scroll;
    bool clip_horizontal;
    bool clip_vertical;

    float corner_radius;
} UIContainerStyle;

void ui_manager_begin_root(
    const UIManager *ui,
    const char *root_id,
    UIContainerStyle style
);

void ui_manager_begin_overlay_root(
    const UIManager *ui,
    const char *root_id,
    UIContainerStyle style
);

void ui_manager_begin_container(
    const UIManager *ui,
    const char *id,
    UIContainerStyle style
);

void ui_manager_end_container(const UIManager *ui);

void ui_manager_text(
    const UIManager *ui,
    const char *text,
    UITextStyle style
);

UIButtonResult ui_manager_button(
    UIManager *ui,
    const char *id,
    const char *label,
    UIButtonStyle style
);

void ui_manager_texture(
    UIManager *ui,
    TextureHandle texture,
    UITextureStyle style
);

void ui_manager_texture_region(
    UIManager *ui,
    TextureHandle texture,
    UITextureRegionStyle style
);

UIButtonStyle ui_manager_default_button_style(void);

/* Applies to buttons declared from this point until changed or the next UI frame. */
void ui_manager_set_interactions_enabled(UIManager *ui, bool enabled);

#endif // UI_MANAGER_H
