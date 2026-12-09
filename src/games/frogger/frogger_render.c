
#include <math.h>
#include <stddef.h>
#include "raylib.h"
#include "engine/core/engine_context.h"
#include "engine/renderer/renderer.h"
#include "games/frogger/frogger_render.h"
#include "games/frogger/frogger_internal.h"
#include "games/frogger/frogger_logic.h"

#define STREET_CELL_SIZE 40
#define MOTOR_SPRITE_WIDTH 480
#define MOTOR_SPRITE_HEIGHT 480
#define TRICYCLE_SPRITE_WIDTH 1522
#define TRICYCLE_SPRITE_HEIGHT 1033

// Draw through the shared renderer only when the handle is valid.
static bool draw_sprite(const EngineContext *engine, TextureHandle texture, Rectangle dest) {
    return engine != NULL && engine->assets != NULL && texture.generation != 0 &&
           renderer_draw_texture(engine->assets, texture, dest);
}

// Repeat terrain tiles rather than stretching one image across the lane.
static void draw_lane_background(
    const frogger_runtime *runtime,
    const EngineContext *engine,
    LaneType lane,
    int x,
    int y,
    int width
) {
    Color fallback = (Color){68, 72, 82, 255};
    TextureHandle texture = runtime->sprites.sidewalk;
    int tile_width = STREET_CELL_SIZE;

    if (lane == LANE_KALSADA) {
        texture = runtime->sprites.road;
        fallback = (Color){26, 28, 34, 255};
        tile_width = STREET_CELL_SIZE * 3;
    } else if (lane == LANE_BAHA) {
        texture = runtime->sprites.water;
        fallback = (Color){22, 68, 112, 255};
    }

    DrawRectangle(x, y, width, STREET_CELL_SIZE, fallback);
    for (int drawn = 0; drawn < width; drawn += tile_width) {
        int remaining = width - drawn;
        int this_width = remaining < tile_width ? remaining : tile_width;
        if (!draw_sprite(engine, texture,
                (Rectangle){(float)(x + drawn), (float)y,
                            (float)this_width, (float)STREET_CELL_SIZE})) {

            break;
        }
    }
}

static void draw_vehicle_or_plank(
    const frogger_runtime *runtime,
    const EngineContext *engine,
    LaneObject obj,
    int draw_x,
    int draw_w,
    int row_y,
    float lane_speed,
    bool fishball_active
) {
    TextureHandle texture = TEXTURE_HANDLE_INVALID;
    int source_width = 480;
    int source_height = 480;
    switch (obj.kind) {
        case OBJ_MOTOR:
            texture = runtime->sprites.motor_green;
            source_width = MOTOR_SPRITE_WIDTH;
            source_height = MOTOR_SPRITE_HEIGHT;
            break;
        case OBJ_TRICYCLE:
            texture = runtime->sprites.tricycle_gold;
            source_width = TRICYCLE_SPRITE_WIDTH;
            source_height = TRICYCLE_SPRITE_HEIGHT;
            break;
        case OBJ_JEEPNEY:
            texture = runtime->sprites.jeepney;
            source_width = 1056;
            break;
        case OBJ_BUS:
            texture = runtime->sprites.bus;
            source_width = 1536;
            break;
        case OBJ_PLANK:
            texture = runtime->sprites.plank;
            break;
        default:
            break;
    }

    Rectangle dest = {(float)draw_x, (float)row_y + 1.0f,
                      (float)draw_w, (float)(STREET_CELL_SIZE - 2)};
    bool drawn = false;
    if (engine != NULL && engine->assets != NULL && texture.generation != 0) {

        // A negative source width mirrors left-moving sprites.
        Rectangle source = {0, 0,
            lane_speed < 0.0f ? -(float)source_width : (float)source_width,
            (float)source_height};
        drawn = renderer_draw_texture_region(
            engine->assets, texture, source, dest, (Vector2){0, 0}, 0.0f);
    }

    // Missing textures fall back to colored shapes.
    if (!drawn) {

        if (obj.kind == OBJ_PLANK) {
            DrawRectangle(draw_x + 2, row_y + 6,
                          draw_w - 4, STREET_CELL_SIZE - 12, BROWN);
            DrawRectangleLines(draw_x + 2, row_y + 6,
                               draw_w - 4, STREET_CELL_SIZE - 12, BEIGE);
        } else {
            Color fallback = obj.kind == OBJ_BUS ? RED :
                             obj.kind == OBJ_JEEPNEY ? ORANGE :
                             obj.kind == OBJ_TRICYCLE ? GOLD : LIME;
            DrawRectangle(draw_x + 2, row_y + 5,
                          draw_w - 4, STREET_CELL_SIZE - 10, fallback);
            DrawRectangleLines(draw_x + 2, row_y + 5,
                               draw_w - 4, STREET_CELL_SIZE - 10, WHITE);
        }
    }

    if (fishball_active && obj.kind != OBJ_PLANK) {
        DrawRectangleLines(draw_x + 1, row_y + 2,
                           draw_w - 2, STREET_CELL_SIZE - 4, GOLD);
        DrawRectangleLines(draw_x + 2, row_y + 3,
                           draw_w - 4, STREET_CELL_SIZE - 6, SKYBLUE);
    }
}

static void draw_street_food_pickup(
    const frogger_runtime *runtime,
    const EngineContext *engine,
    PickupType type,
    int cell_x,
    int row_y
) {
    if (type == PICKUP_NONE)
        return;

    float bob = sinf((float)GetTime() * 6.0f) * 3.0f;
    TextureHandle texture = type == PICKUP_KWEKKWEK
        ? runtime->sprites.kwekkwek : runtime->sprites.fishball;
    Rectangle dest = {(float)cell_x + 1.0f, (float)row_y + bob + 1.0f,
                      (float)(STREET_CELL_SIZE - 2),
                      (float)(STREET_CELL_SIZE - 2)};
    if (draw_sprite(engine, texture, dest))
        return;

    int cx = cell_x + STREET_CELL_SIZE / 2;
    int cy = row_y + STREET_CELL_SIZE / 2 + (int)bob;
    DrawLine(cx - 12, cy + 12, cx + 12, cy - 12, BEIGE);
    Color color = type == PICKUP_KWEKKWEK ? ORANGE : RAYWHITE;
    DrawCircle(cx - 4, cy + 4, 6, color);
    DrawCircle(cx + 4, cy - 4, 6, color);
}

static void draw_cat(
    const frogger_runtime *runtime,
    const EngineContext *engine,
    int offset_x,
    int offset_y,
    int board_height
) {
    float remaining = 0.0f;
    float jump = 0.0f;
    if (!runtime->game_over && runtime->hop_ease_timer > 0.0f &&
        runtime->hop_ease_duration > 0.0f) {
        remaining = runtime->hop_ease_timer / runtime->hop_ease_duration;
        if (remaining > 1.0f) remaining = 1.0f;
        float progress = 1.0f - remaining;
        jump = 4.0f * progress * (1.0f - progress);
    }

    // Interpolate the drawing position; collisions still use the grid position.
    float world_x = runtime->player_float_x + runtime->hop_offset_x * remaining;
    float world_row = (float)runtime->player.posY + runtime->hop_offset_y * remaining;
    float center_x = (float)offset_x + (world_x + 0.5f) * STREET_CELL_SIZE;
    float feet_y = (float)(offset_y + board_height) -
                   (world_row - runtime->camera_row) * STREET_CELL_SIZE - 3.0f;

    DrawEllipse((int)center_x, (int)feet_y,
                10.0f - jump * 2.0f, 3.0f, Fade(BLACK, 0.28f));

    if (runtime->kwekkwek_timer > 0.0f || runtime->fishball_timer > 0.0f) {
        Color buff_color = runtime->kwekkwek_timer > 0.0f ? ORANGE : SKYBLUE;
        DrawEllipseLines((int)center_x, (int)feet_y, 16.0f, 5.0f, buff_color);
    }

    float width = 36.0f - jump * 2.0f;
    float height = 36.0f + jump * 2.0f;
    Rectangle dest = {
        center_x - width * 0.5f,
        feet_y - height - jump * 8.0f,
        width,
        height
    };

    if (!draw_sprite(engine, runtime->sprites.cat, dest)) {
        DrawRectangle((int)dest.x + 5, (int)dest.y + 10,
                      (int)dest.width - 10, (int)dest.height - 10, ORANGE);
        DrawRectangle((int)dest.x + 5, (int)dest.y + 5, 7, 7, ORANGE);
        DrawRectangle((int)(dest.x + dest.width) - 12,
                      (int)dest.y + 5, 7, 7, ORANGE);
    }
}

void frogger_render_game(const frogger_runtime *runtime, const EngineContext *engine) {
    int board_width  = FROGGER_COLS * STREET_CELL_SIZE;
    int board_height = FROGGER_VISIBLE_ROWS * STREET_CELL_SIZE;

    int offset_x = 50;
    int offset_y = (GetScreenHeight() - board_height) / 2;

    DrawRectangle(offset_x - 3, offset_y - 3, board_width + 6, board_height + 6, DARKGRAY);

    int panel_x = offset_x + board_width + 50;
    DrawText("TAWID KALSADA", panel_x, offset_y + 7, 40, PINK);
    DrawLine(
        panel_x,
        offset_y + 60,
        panel_x + MeasureText("TAWID KALSADA", 40),
        offset_y + 60,
        GOLD
    );

    DrawRectangle(panel_x, 150, 440, 265, DARKGRAY);
    DrawRectangle(panel_x + 6, 150, 434, 265, (Color){20, 25, 30, 255});
    DrawText("STATISTICS", panel_x + 20, 170, 30, GOLD);
    DrawText(TextFormat("SCORE: %d", runtime->score), panel_x + 40, 230, 20, GOLD);
    DrawText(TextFormat("HI-SCORE: %d", runtime->current_hi_score), panel_x + 40, 260, 20, GOLD);
    DrawText(TextFormat("SPEED: %.1fx", runtime->scroll_speed), panel_x + 40, 290, 20, SKYBLUE);

    float margin = ((float)runtime->player.posY - (runtime->camera_row - 0.35f)) / ((float)FROGGER_VISIBLE_ROWS * 0.55f);
    if (margin < 0.0f) margin = 0.0f;
    if (margin > 1.0f) margin = 1.0f;

    Color bar_color = GREEN;
    if (runtime->kwekkwek_timer > 0.0f) {
        margin = 1.0f;
        bar_color = GREEN;
    } else if (margin < 0.25f) {
        bar_color = RED;
    } else if (margin < 0.50f) {
        bar_color = ORANGE;
    }

    DrawText("ORAS / STAMINA:", panel_x + 40, 322, 16, LIGHTGRAY);
    DrawRectangleLines(panel_x + 200, 322, 180, 16, GRAY);
    DrawRectangle(panel_x + 202, 324, (int)(176.0f * margin), 12, bar_color);

    const int base_y = 352;
    int buff_y = base_y;

    if (runtime->kwekkwek_timer > 0.0f) {
        DrawText(TextFormat("KWEK-KWEK (FREEZE): %.1fs", runtime->kwekkwek_timer), panel_x + 40, buff_y, 17, ORANGE);
        buff_y += 24;
    }
    if (runtime->fishball_timer > 0.0f) {
        DrawText(TextFormat("FISHBALL (RIDE CARS): %.1fs", runtime->fishball_timer), panel_x + 40, buff_y, 17, SKYBLUE);
        buff_y += 24;
    }
    if (buff_y == base_y) {
        DrawText("BUFFS: KWEK-KWEK / FISHBALL", panel_x + 40, 355, 16, DARKGRAY);
    }

    // Clip all moving lanes to the playfield.
    BeginScissorMode(offset_x, offset_y, board_width, board_height);

    int min_row = (int)runtime->camera_row - 1;
    int max_row = (int)runtime->camera_row + FROGGER_VISIBLE_ROWS + 1;
    bool fishball_active = (runtime->fishball_timer > 0.0f);

    for (int w_row = min_row; w_row <= max_row; w_row++) {
        if (w_row < 0)
            continue;

        const StreetRow *row = frogger_get_row(runtime, w_row);
        float screen_row_offset = (float)w_row - runtime->camera_row;
        int row_y = offset_y + board_height - (int)((screen_row_offset + 1.0f) * STREET_CELL_SIZE);

        draw_lane_background(runtime, engine, row->type,
                             offset_x, row_y, board_width);

        if (row->type == LANE_KALSADA) {
            for (int c = 0; c < FROGGER_COLS; c += 2) {
                DrawRectangle(
                    offset_x + c * STREET_CELL_SIZE + 8,
                    row_y + STREET_CELL_SIZE - 3,
                    STREET_CELL_SIZE / 2,
                    2,
                    (Color){90, 90, 70, 255}
                );
            }
        }

        if (row->type == LANE_SIDEWALK) {
            for (int c = 0; c < FROGGER_COLS; c++) {
                if (street_row_is_blocked(row, c)) {
                    int post_x = offset_x + c * STREET_CELL_SIZE;
                    Rectangle dest = {(float)post_x + 4, (float)row_y + 4,
                                      STREET_CELL_SIZE - 8, STREET_CELL_SIZE - 8};
                    if (!draw_sprite(engine, runtime->sprites.barrier, dest)) {
                        DrawRectangle(post_x + 8, row_y + 8,
                                      STREET_CELL_SIZE - 16,
                                      STREET_CELL_SIZE - 16, DARKBROWN);
                        DrawRectangleLines(post_x + 8, row_y + 8,
                                           STREET_CELL_SIZE - 16,
                                           STREET_CELL_SIZE - 16, ORANGE);
                    }
                }
            }
        }

        if (runtime->active_pickup_type != PICKUP_NONE &&
            runtime->active_pickup_row == w_row &&
            runtime->active_pickup_col >= 0 &&
            runtime->active_pickup_col < FROGGER_COLS) {
            int pick_x = offset_x + runtime->active_pickup_col * STREET_CELL_SIZE;
            draw_street_food_pickup(runtime, engine,
                                    runtime->active_pickup_type, pick_x, row_y);
        }

        for (int i = 0; i < row->object_count; i++) {
            LaneObject obj = row->objects[i];
            int obj_x = offset_x + (int)(obj.x * STREET_CELL_SIZE);
            int obj_w = (int)(obj.width * STREET_CELL_SIZE);

            draw_vehicle_or_plank(runtime, engine, obj,
                                  obj_x, obj_w, row_y, row->speed, fishball_active);
        }
    }

    draw_cat(runtime, engine, offset_x, offset_y, board_height);

    if (runtime->popup_timer > 0.0f && runtime->popup_text != NULL) {
        int pw = MeasureText(runtime->popup_text, 20);
        int pop_x = offset_x + (board_width - pw) / 2;
        int pop_y = offset_y + 18;
        DrawRectangle(pop_x - 10, pop_y - 6, pw + 20, 32, Fade(BLACK, 0.78f));
        DrawRectangleLines(pop_x - 10, pop_y - 6, pw + 20, 32, GOLD);
        DrawText(runtime->popup_text, pop_x, pop_y, 20, GOLD);
    }

    if (runtime->game_over) {
        DrawRectangle(offset_x, offset_y, board_width, board_height, Fade(BLACK, 0.72f));
        const char *msg1 = "GAME OVER!";
        Color msg_color = RED;
        if (runtime->death_reason == DEATH_NASAGASAAN) {
            msg1 = "NASAGASAAN!";
            msg_color = RED;
        } else if (runtime->death_reason == DEATH_NALUNOD) {
            msg1 = "NALUNOD!";
            msg_color = SKYBLUE;
        } else if (runtime->death_reason == DEATH_NADAPA) {
            msg1 = "NADAPA!";
            msg_color = ORANGE;
        }
        const char *msg2 = "PRESS ENTER / SPACE TO RETRY";
        int w1 = MeasureText(msg1, 36);
        int w2 = MeasureText(msg2, 18);
        int x1 = offset_x + (board_width - w1) / 2;
        int x2 = offset_x + (board_width - w2) / 2;
        DrawText(msg1, x1, offset_y + board_height / 2 - 30, 36, msg_color);
        DrawText(msg2, x2, offset_y + board_height / 2 + 18, 18, WHITE);
    }
    EndScissorMode();
    DrawText("WASD / ARROWS: MOVE     Q: MENU     ESC: QUIT", panel_x, 435, 18, GRAY);
    if (runtime->missing_sprites > 0) {
        DrawText(TextFormat("MISSING TEXTURES: %u", runtime->missing_sprites),
                 panel_x, 480, 20, ORANGE);
        DrawText("Check these files, then rebuild the project.",
                 panel_x, 510, 16, LIGHTGRAY);
        if (runtime->first_missing_sprite != NULL)
            DrawText(runtime->first_missing_sprite, panel_x, 535, 16, RAYWHITE);
    }
}
