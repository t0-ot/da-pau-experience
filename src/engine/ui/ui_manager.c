#include "engine/ui/ui_manager.h"
#include "ui_manager_internal.h"

#include "raylib.h"
#include "../assets/asset_manager_internal.h"
#include "../assets/texture_backend.h"
#include "engine/renderer/renderer.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#define SCROLL_SENSITIVITY 5

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct UIImageData {
    TextureHandle texture;
    Rectangle source;

    struct UIImageData *next;
} UIImageData;

typedef struct {
    uint32_t id;
    bool was_hovered;
    size_t last_seen_frame;
} UIButtonState;

struct UIManager {
    AssetManager *assets;

    // Clay memory
    void *clay_memory;
    size_t clay_memory_size;
    Clay_Arena clay_arena;
    Clay_Context *clay_context;

    // Rendering resources
    Font font;
    bool owns_font;

    GameInput input;

    UIImageData *image_data;

    // Reusable buffer for null-terminated text
    char *text_buffer;
    size_t text_buffer_capacity;

    // Button interaction state
    UIButtonState *button_states;
    size_t button_state_count;
    size_t button_state_capacity;
    size_t frame_number;

    bool interactions_enabled;

    // Generated render commands
    Clay_RenderCommandArray render_commands;
};

static Clay_LayoutDirection ui_to_clay_direction(UILayoutDirection direction) {
    switch (direction) {
        case UI_LAYOUT_HORIZONTAL:
            return CLAY_LEFT_TO_RIGHT;

        case UI_LAYOUT_VERTICAL:
        default:
            return CLAY_TOP_TO_BOTTOM;
    }
}

static Clay_LayoutAlignmentX ui_to_clay_align_x(UIAlignment alignment) {
    switch (alignment) {
        case UI_ALIGN_START:
            return CLAY_ALIGN_X_LEFT;

        case UI_ALIGN_END:
            return CLAY_ALIGN_X_RIGHT;

        case UI_ALIGN_CENTER:
        default:
            return CLAY_ALIGN_X_CENTER;
    }
}

static Clay_LayoutAlignmentY ui_to_clay_align_y(UIAlignment alignment) {
    switch (alignment) {
        case UI_ALIGN_START:
            return CLAY_ALIGN_Y_TOP;

        case UI_ALIGN_END:
            return CLAY_ALIGN_Y_BOTTOM;

        case UI_ALIGN_CENTER:
        default:
            return CLAY_ALIGN_Y_CENTER;
    }
}

static Color ui_to_raylib_color(Clay_Color color) {
    return (Color){
        .r = (unsigned char)color.r,
        .g = (unsigned char)color.g,
        .b = (unsigned char)color.b,
        .a = (unsigned char)color.a
    };
}
static bool ui_ensure_text_buffer(UIManager *ui, size_t required_size) {
    if (required_size <= ui->text_buffer_capacity) {
        return true;
    }

    char *new_buffer = realloc(ui->text_buffer, required_size);

    if (!new_buffer) {
        return false;
    }

    ui->text_buffer = new_buffer;
    ui->text_buffer_capacity = required_size;

    return true;
}

static Clay_Dimensions ui_measure_text(
    Clay_StringSlice text,
    Clay_TextElementConfig *config,
    void *user_data
) {
    UIManager *ui = user_data;

    size_t required_size = (size_t)text.length + 1;

    if (!ui_ensure_text_buffer(ui, required_size)) {
        return (Clay_Dimensions){ 0 };
    }

    if (text.length > 0) {
        memcpy(ui->text_buffer, text.chars, (size_t)text.length);
    }

    ui->text_buffer[text.length] = '\0';

    Vector2 measured = MeasureTextEx(
        ui->font,
        ui->text_buffer,
        (float)config->fontSize,
        (float)config->letterSpacing
    );

    return (Clay_Dimensions){
        .width = measured.x,
        .height = measured.y
    };
}

void ui_manager_text(
    const UIManager *ui,
    const char *text,
    UITextStyle style
) {
    if (!ui || !text || text[0] == '\0') {
        return;
    }

    Clay_TextAlignment alignment = CLAY_TEXT_ALIGN_CENTER;

    switch (style.alignment) {
        case UI_TEXT_ALIGN_LEFT:
            alignment = CLAY_TEXT_ALIGN_LEFT;
            break;

        case UI_TEXT_ALIGN_CENTER:
            alignment = CLAY_TEXT_ALIGN_CENTER;
            break;

        case UI_TEXT_ALIGN_RIGHT:
            alignment = CLAY_TEXT_ALIGN_RIGHT;
            break;
    }

    Clay_String clay_text = {
        .isStaticallyAllocated = false,
        .length = (int32_t)strlen(text),
        .chars = text
    };

    CLAY_TEXT(
        clay_text,
        CLAY_TEXT_CONFIG({
            .textColor = {
                style.color.r,
                style.color.g,
                style.color.b,
                style.color.a
            },
            .fontSize = style.font_size,
            .textAlignment = alignment
        })
    );
}

UIManager *ui_manager_create(AssetManager *assets) {
    if (!assets) {
        return NULL;
    }

    UIManager *ui = calloc(1, sizeof(*ui));

    if (!ui) {
        return NULL;
    }

    ui->clay_memory_size = Clay_MinMemorySize();
    ui->clay_memory = malloc(ui->clay_memory_size);

    if (!ui->clay_memory) {
        free(ui);
        return NULL;
    }

    ui->assets = assets;

    ui->clay_arena = Clay_CreateArenaWithCapacityAndMemory(
        ui->clay_memory_size,
        ui->clay_memory
    );

    Clay_Dimensions screen_dimensions = {
        .width = (float)GetScreenWidth(),
        .height = (float)GetScreenHeight()
    };

    ui->clay_context = Clay_Initialize(
        ui->clay_arena,
        screen_dimensions,
        (Clay_ErrorHandler){ 0 }
    );

    if (!ui->clay_context) {
        free(ui->clay_memory);
        free(ui);
        return NULL;
    }

    ui->font = LoadFont("assets/Minecraft.ttf");
    ui->owns_font = true;

    if (ui->font.texture.id == 0) {
        TraceLog(
            LOG_WARNING,
            "Failed to load UI font. Falling back to default font."
        );

        ui->font = GetFontDefault();
        ui->owns_font = false;
    }

    Clay_SetMeasureTextFunction(ui_measure_text, ui);

    ui->interactions_enabled = true;

    return ui;
}

void ui_manager_destroy(UIManager *ui) {
    if (!ui) {
        return;
    }

    UIImageData *data = ui->image_data;

    while (data) {
        UIImageData *next = data->next;
        free(data);
        data = next;
    }

    free(ui->text_buffer);
    free(ui->button_states);
    free(ui->clay_memory);
    if (ui->owns_font)
        UnloadFont(ui->font);
    free(ui);
}

void ui_manager_begin_frame(UIManager *ui, const GameInput *input, float delta_time, size_t frame_count) {
    if (!ui || !input) {
        return;
    }

    // Store a copy of the current frame's input.
    ui->input = *input;

    ui->frame_number = frame_count;
    ui->interactions_enabled = true;

    Clay_SetLayoutDimensions((Clay_Dimensions){
        .width = (float)GetScreenWidth(),
        .height = (float)GetScreenHeight()
    });

    Clay_SetPointerState(
        (Clay_Vector2){
            .x = input->mouse_x,
            .y = input->mouse_y
        },
        input->mouse_left_down
    );

    Clay_UpdateScrollContainers(
        true,
        (Clay_Vector2) {
            .x = input->scroll_x * SCROLL_SENSITIVITY,
            .y = input->scroll_y * SCROLL_SENSITIVITY
        },
        delta_time
    );

    Clay_BeginLayout();
}

static void ui_manager_begin_layout_root(
    const UIManager *ui,
    const char *root_id,
    UIContainerStyle style,
    bool overlay
) {
    if (!ui || !root_id) {
        return;
    }

    Clay_String clay_id = {
        .isStaticallyAllocated = true,
        .length = (int32_t)strlen(root_id),
        .chars = root_id
    };

    Clay__OpenElement();

    Clay_ElementDeclaration declaration = {
        .id = Clay_GetElementId(clay_id),
        .layout = {
            .sizing = {
                .width = CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_GROW(0)
            },
            .layoutDirection = ui_to_clay_direction(style.direction),
            .childAlignment = {
                .x = ui_to_clay_align_x(style.align_x),
                .y = ui_to_clay_align_y(style.align_y)
            },
            .childGap = style.gap,
            .padding = (Clay_Padding){
                .left = style.padding.left,
                .right = style.padding.right,
                .top = style.padding.top,
                .bottom = style.padding.bottom

            }

        },
        .backgroundColor = style.has_background
            ? (Clay_Color){
                style.background_color.r,
                style.background_color.g,
                style.background_color.b,
                style.background_color.a
            }
            : (Clay_Color){ 0, 0, 0, 0 },
        .cornerRadius = {
            .topLeft = style.corner_radius,
            .topRight = style.corner_radius,
            .bottomLeft = style.corner_radius,
            .bottomRight = style.corner_radius
        },
        .clip = {
            .horizontal = style.clip_horizontal,
            .vertical = style.clip_vertical,
            .childOffset = style.has_scroll ? Clay_GetScrollOffset() : (Clay_Vector2){0, 0}
        }
    };

    if (overlay) {
        declaration.floating = (Clay_FloatingElementConfig){
            .zIndex = 1000,
            .attachTo = CLAY_ATTACH_TO_ROOT
        };
    }

    Clay__ConfigureOpenElement(declaration);
}

void ui_manager_begin_root(
    const UIManager *ui,
    const char *root_id,
    UIContainerStyle style
) {
    ui_manager_begin_layout_root(ui, root_id, style, false);
}

void ui_manager_begin_overlay_root(
    const UIManager *ui,
    const char *root_id,
    UIContainerStyle style
) {
    ui_manager_begin_layout_root(ui, root_id, style, true);
}

void ui_manager_end_frame(UIManager *ui) {
    if (!ui) {
        return;
    }

    ui->render_commands = Clay_EndLayout();
}

void ui_manager_draw(UIManager *ui) {
    if (!ui) {
        return;
    }

    for (int32_t i = 0; i < ui->render_commands.length; i++) {
        Clay_RenderCommand *command =
            Clay_RenderCommandArray_Get(&ui->render_commands, i);

        switch (command->commandType) {
            case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
                Clay_BoundingBox bounds = command->boundingBox;
                const Clay_RectangleRenderData *data = &command->renderData.rectangle;

                DrawRectangleRounded(
                    (Rectangle){bounds.x,
                        bounds.y,
                        bounds.width,
                        bounds.height
                    },
                    data->cornerRadius.topLeft,
                    8,
                    ui_to_raylib_color(data->backgroundColor)
                );

                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_TEXT: {
                Clay_BoundingBox bounds = command->boundingBox;
                Clay_TextRenderData *data = &command->renderData.text;

                size_t required_size = (size_t)data->stringContents.length + 1;

                if (!ui_ensure_text_buffer(ui, required_size)) {
                    break;
                }

                if (data->stringContents.length > 0) {
                    memcpy(
                        ui->text_buffer,
                        data->stringContents.chars,
                        (size_t)data->stringContents.length
                    );
                }

                ui->text_buffer[data->stringContents.length] = '\0';

                DrawTextEx(
                    ui->font,
                    ui->text_buffer,
                    (Vector2){ bounds.x, bounds.y },
                    (float)data->fontSize,
                    (float)data->letterSpacing,
                    ui_to_raylib_color(data->textColor)
                );

                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
                Clay_BoundingBox bounds = command->boundingBox;
                BeginScissorMode((int)roundf(bounds.x), (int)roundf(bounds.y), (int)roundf(bounds.width), (int)roundf(bounds.height));
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END: {
                EndScissorMode();
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
                Clay_BoundingBox bounds = command->boundingBox;

                const UIImageData *data = command->renderData.image.imageData;

                if (!data) {
                    break;
                }

                renderer_draw_texture_region(
                    ui->assets,
                    data->texture,
                    data->source,
                    (Rectangle){
                        .x = bounds.x,
                        .y = bounds.y,
                        .width = bounds.width,
                        .height = bounds.height
                    },
                    (Vector2){ 0 },
                    0.0f
                );

                break;
            }

            default:
                break;
        }
    }
    UIImageData *data = ui->image_data;

    while (data) {
        UIImageData *next = data->next;
        free(data);
        data = next;
    }

    ui->image_data = NULL;
}


void ui_manager_begin_container(
    const UIManager *ui,
    const char *id,
    UIContainerStyle style
) {
    if (!ui || !id) {
        return;
    }

    Clay_String clay_id = {
        .isStaticallyAllocated = false,
        .length = (int32_t)strlen(id),
        .chars = id
    };

    Clay__OpenElement();

    Clay__ConfigureOpenElement((Clay_ElementDeclaration){
        .id = Clay_GetElementId(clay_id),

        .layout = {
            .sizing = {
                .width = style.width > 0.0f
                    ? CLAY_SIZING_FIXED(style.width)
                    : CLAY_SIZING_FIT(0, FLT_MAX),

                .height = style.height > 0.0f
                    ? CLAY_SIZING_FIXED(style.height)
                    : CLAY_SIZING_FIT(0, FLT_MAX)
            },

            .layoutDirection = ui_to_clay_direction(style.direction),

            .childAlignment = {
                .x = ui_to_clay_align_x(style.align_x),
                .y = ui_to_clay_align_y(style.align_y)
            },

            .childGap = style.gap,
            .padding = (Clay_Padding){
                .left = style.padding.left,
                .right = style.padding.right,
                .top = style.padding.top,
                .bottom = style.padding.bottom

            }
        },

        .backgroundColor = style.has_background
            ? (Clay_Color){
                style.background_color.r,
                style.background_color.g,
                style.background_color.b,
                style.background_color.a
            }
            : (Clay_Color){ 0, 0, 0, 0 },

        .cornerRadius = {
            .topLeft = style.corner_radius,
            .topRight = style.corner_radius,
            .bottomLeft = style.corner_radius,
            .bottomRight = style.corner_radius
        },
        .clip = {
            .horizontal = style.clip_horizontal,
            .vertical = style.clip_vertical,
            .childOffset = style.has_scroll ? Clay_GetScrollOffset() : (Clay_Vector2){0, 0}
        }
    });
}

void ui_manager_end_container(const UIManager *ui) {
    if (!ui) return;

    Clay__CloseElement();
}

static UIImageData *ui_create_image_data(
    UIManager *ui,
    TextureHandle texture,
    Rectangle source
) {
    UIImageData *data = malloc(sizeof(*data));

    if (!data) {
        return NULL;
    }

    data->texture = texture;
    data->source = source;

    data->next = ui->image_data;
    ui->image_data = data;

    return data;
}
// cppcheck-suppress unusedFunction
void ui_manager_texture(
    UIManager *ui,
    TextureHandle texture,
    UITextureStyle style
) {
    if (!ui || style.width < 0.0f || style.height < 0.0f) {
        return;
    }

    bool is_fallback = false;

    const TextureResource *resource = asset_manager_resolve_texture(
        ui->assets,
        texture,
        &is_fallback
    );

    if (!resource) {
        return;
    }

    int texture_width = 0;
    int texture_height = 0;

    texture_backend_get_size(
        resource,
        &texture_width,
        &texture_height
    );

    if (texture_width <= 0 || texture_height <= 0) {
        return;
    }

    float width = style.width;
    float height = style.height;

    float aspect_ratio = (float)texture_width / (float)texture_height;

    // Both dimensions are automatic.
    if (width == 0.0f && height == 0.0f) {
        width = (float)texture_width;
        height = (float)texture_height;
    }
    // Calculate the missing height.
    else if (height == 0.0f) {
        height = width / aspect_ratio;
    }
    // Calculate the missing width.
    else if (width == 0.0f) {
        width = height * aspect_ratio;
    }
    // Both dimensions were specified.
    else if (style.preserve_aspect_ratio) {
        float scale_x = width / (float)texture_width;
        float scale_y = height / (float)texture_height;

        float scale = scale_x < scale_y ? scale_x : scale_y;

        width = (float)texture_width * scale;
        height = (float)texture_height * scale;
    }

    UIImageData *image_data = ui_create_image_data(
        ui,
        texture,
        (Rectangle){
            .x = 0.0f,
            .y = 0.0f,
            .width = (float)texture_width,
            .height = (float)texture_height
        }
    );

    if (!image_data) {
        return;
    }

    CLAY({
        .layout = {
            .sizing = {
                .width = CLAY_SIZING_FIXED(width),
                .height = CLAY_SIZING_FIXED(height)
            }
        },
        .image = {
            .imageData = image_data
        }
    }) {}
}
// cppcheck-suppress unusedFunction
void ui_manager_texture_region(
    UIManager *ui,
    TextureHandle texture,
    UITextureRegionStyle style
) {
    if (!ui ||
        style.source.width <= 0.0f ||
        style.source.height <= 0.0f ||
        style.width <= 0.0f ||
        style.height <= 0.0f) {
        return;
    }

    float width = style.width;
    float height = style.height;

    if (style.preserve_aspect_ratio) {
        float scale_x = width / style.source.width;
        float scale_y = height / style.source.height;

        float scale = scale_x < scale_y ? scale_x : scale_y;

        width = style.source.width * scale;
        height = style.source.height * scale;
    }

    UIImageData *image_data = ui_create_image_data(
        ui,
        texture,
        style.source
    );

    if (!image_data) {
        return;
    }

    CLAY({
        .layout = {
            .sizing = {
                .width = CLAY_SIZING_FIXED(width),
                .height = CLAY_SIZING_FIXED(height)
            }
        },
        .image = {
            .imageData = image_data
        }
    }) {}
}

static UIButtonState *ui_get_button_state(
    UIManager *ui,
    uint32_t id
) {
    // Look for an existing button.
    for (size_t i = 0; i < ui->button_state_count; i++) {
        if (ui->button_states[i].id == id) {
            return &ui->button_states[i];
        }
    }

    // Grow the array when necessary.
    if (ui->button_state_count >= ui->button_state_capacity) {
        size_t new_capacity = ui->button_state_capacity == 0
            ? 8
            : ui->button_state_capacity * 2;

        UIButtonState *new_states = realloc(
            ui->button_states,
            new_capacity * sizeof(*new_states)
        );

        if (!new_states) {
            return NULL;
        }

        ui->button_states = new_states;
        ui->button_state_capacity = new_capacity;
    }

    // Create a new button state.
    UIButtonState *state =
        &ui->button_states[ui->button_state_count++];

    *state = (UIButtonState){
        .id = id
    };

    return state;
}

UIButtonStyle ui_manager_default_button_style(void) {
    return (UIButtonStyle){
        .width = 0,
        .height = 56,

        .color = { 55, 55, 75, 255 },
        .hover_color = { 85, 85, 115, 255 },
        .pressed_color = { 110, 110, 150, 255 },

        .texture = TEXTURE_HANDLE_INVALID,
        .hover_texture = TEXTURE_HANDLE_INVALID,
        .pressed_texture = TEXTURE_HANDLE_INVALID,

        .text_color = RAYWHITE,
        .font_size = 24,

        .corner_radius = 0.2
    };
}

static TextureResource *ui_resolve_button_texture(
    const UIManager *ui,
    UIButtonStyle style,
    bool hovered,
    bool pressed,
    TextureHandle *selected
) {
    TextureHandle candidates[3];
    size_t count = 0;

    if (pressed) {
        candidates[count++] = style.pressed_texture;
        candidates[count++] = style.hover_texture;
        candidates[count++] = style.texture;
    } else if (hovered || style.focused) {
        candidates[count++] = style.hover_texture;
        candidates[count++] = style.texture;
    } else {
        candidates[count++] = style.texture;
    }

    for (size_t i = 0; i < count; i++) {
        TextureResource *resource = asset_manager_resolve_texture(
            ui->assets,
            candidates[i],
            NULL
        );

        if (resource != NULL) {
            *selected = candidates[i];
            return resource;
        }
    }

    return NULL;
}

UIButtonResult ui_manager_button(UIManager *ui, const char *id, const char *label, UIButtonStyle style) {
    if (!ui || !id || !label) {
        return (UIButtonResult){0};
    }

    // Create a Clay ID from the runtime string.
    Clay_String clay_id = {
        .isStaticallyAllocated = false,
        .length = (int32_t)strlen(id),
        .chars = id
    };

    Clay_ElementId button_id = Clay_GetElementId(clay_id);

    // Check whether this specific button is hovered.
    bool hovered = ui->interactions_enabled && Clay_PointerOver(button_id);

    UIButtonState *state = ui_get_button_state(ui, button_id.id);

    bool was_hovered = state && state->last_seen_frame == ui->frame_number - 1 && state->was_hovered;

    bool hover_started = hovered && !was_hovered;
    bool hover_ended = !hovered && was_hovered;

    if (state) {
        state->was_hovered = hovered;
        state->last_seen_frame = ui->frame_number;
    }

    bool pressed = ui->interactions_enabled && hovered && ui->input.mouse_left_down;
    bool activated = ui->interactions_enabled && hovered && ui->input.mouse_left_pressed;

    TextureHandle selected_texture = TEXTURE_HANDLE_INVALID;

    const TextureResource *texture_resource = ui_resolve_button_texture(
        ui,
        style,
        hovered,
        pressed,
        &selected_texture
    );

    Color background = style.color;

    if (pressed) {
        background = style.pressed_color;
    } else if (hovered || style.focused) {
        background = style.hover_color;
    }

        UIImageData *image_data = NULL;

        if (texture_resource != NULL) {
            int texture_width = 0;
            int texture_height = 0;

            texture_backend_get_size(
                texture_resource,
                &texture_width,
                &texture_height
            );

            if (texture_width > 0 && texture_height > 0) {
                image_data = ui_create_image_data(
                    ui,
                    selected_texture,
                    (Rectangle){
                        0,
                        0,
                        (float)texture_width,
                        (float)texture_height
                    }
                );
            }
        }

    Clay__OpenElement();

    Clay_ElementDeclaration declaration = {
        .id = button_id,

        .layout = {
            .sizing = {
                .width = style.width > 0
                    ? CLAY_SIZING_FIXED(style.width)
                    : CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_FIXED(style.height),
            },

            .layoutDirection = CLAY_TOP_TO_BOTTOM,

            .childAlignment = {
                .x = CLAY_ALIGN_X_CENTER,
                .y = CLAY_ALIGN_Y_CENTER
            }
        },

        .backgroundColor = image_data
            ? (Clay_Color){ 0, 0, 0, 0 }
            : (Clay_Color){
                background.r,
                background.g,
                background.b,
                background.a
            },

        .cornerRadius = {
            .topLeft = style.corner_radius,
            .topRight = style.corner_radius,
            .bottomLeft = style.corner_radius,
            .bottomRight = style.corner_radius
        }
    };

    if (image_data != NULL) {
        declaration.image.imageData = image_data;
    }

    Clay__ConfigureOpenElement(declaration);

    ui_manager_text(ui, label, (UITextStyle) {
        .font_size = style.font_size,
        .color = style.text_color,
        .alignment = UI_TEXT_ALIGN_CENTER
    });

    Clay__CloseElement();

    return (UIButtonResult) {
        .hovered = hovered,
        .clicked = activated,
        .hover_started = hover_started,
        .hover_ended = hover_ended
    };
}

void ui_manager_set_interactions_enabled(UIManager *ui, bool enabled) {
    if (!ui)
        return;
    ui->interactions_enabled = enabled;
}
