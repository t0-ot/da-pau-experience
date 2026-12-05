
#include "raylib.h"
#include "raymath.h"

#include <stddef.h>
#include <math.h>

#include "engine/renderer/renderer.h"
#include "games/tron/tron_render.h"
#include "games/tron/tron_internal.h"
#include "games/tron/tron_logic.h"
#include "engine/input/movement.h"
#include "engine/core/engine_context.h"

#define TRON_CELL_SIZE 20
#define TRON_TRAIL_THICKNESS 8
#define TRON_MAX_ENEMIES 3

static const Color ENEMY_COLORS[] = {
    GOLD,
    ORANGE,
    RED
};

/*
 * Get the direction an entity is currently facing.
 *
 * If the entity has moved, derive its direction from its
 * previous and current head positions.
 *
 * Otherwise, use the supplied fallback direction.
 */
static Point get_cycle_direction(
    const Segmented_entity *cycle,
    const Point *fallback
) {
    if (cycle->segments.amt > 1) {
        int previous_index =
            (cycle->head - 1 + cycle->capacity) % cycle->capacity;

        Point previous = cycle->segments.points[previous_index];
        Point current = cycle->segments.points[cycle->head];

        return (Point) {
            current.posX - previous.posX,
            current.posY - previous.posY
        };
    }

    return *fallback;
}

/*
 * Draw an individual lightcycle and its trail.
 */
static void draw_cycle(
    const AssetManager *manager,
    const Segmented_entity *cycle,
    const Point facing_direction,
    Color color,
    TextureHandle cycle_texture,
    Vector2 cycle_origin,
    Rectangle source_texture,
    int offset_x,
    int offset_y,
    float cycle_move_timer,
    float cycle_move_interval,
    bool has_moved
) {
    if (!cycle->alive || cycle->segments.points == NULL)
        return;

    int dx = facing_direction.posX;
    int dy = facing_direction.posY;

    const int center = (TRON_CELL_SIZE - TRON_TRAIL_THICKNESS) / 2;

    /* 1. Draw connected trail segments. */
    for (int i = 0; i < cycle->segments.amt; i++) {
        int index = (cycle->tail + i) % cycle->capacity;

        if (index == cycle->head)
            continue;

        Point current = cycle->segments.points[index];

        int x = offset_x + current.posX * TRON_CELL_SIZE;
        int y = offset_y + current.posY * TRON_CELL_SIZE;

        /* Draw the center of the segment. */
        DrawRectangle(
            x + center,
            y + center,
            TRON_TRAIL_THICKNESS,
            TRON_TRAIL_THICKNESS,
            color
        );

        /* Connect to the previous segment, if one exists. */
        if (i > 0) {
            int previous_index = (cycle->tail + i - 1) % cycle->capacity;

            Point previous = cycle->segments.points[previous_index];

            int previous_dx = previous.posX - current.posX;
            int previous_dy = previous.posY - current.posY;

            if (previous_dx < 0)
                DrawRectangle(x, y + center,
                              TRON_CELL_SIZE / 2,
                              TRON_TRAIL_THICKNESS, color);
            else if (previous_dx > 0)
                DrawRectangle(x + TRON_CELL_SIZE / 2, y + center,
                              TRON_CELL_SIZE / 2,
                              TRON_TRAIL_THICKNESS, color);
            else if (previous_dy < 0)
                DrawRectangle(x + center, y,
                              TRON_TRAIL_THICKNESS,
                              TRON_CELL_SIZE / 2, color);
            else if (previous_dy > 0)
                DrawRectangle(x + center, y + TRON_CELL_SIZE / 2,
                              TRON_TRAIL_THICKNESS,
                              TRON_CELL_SIZE / 2, color);
        }

        /* Connect to the next segment, including the head. */
        int next_index = (cycle->tail + i + 1) % cycle->capacity;

        Point next = cycle->segments.points[next_index];

        int next_dx = next.posX - current.posX;
        int next_dy = next.posY - current.posY;

        if (next_dx < 0)
            DrawRectangle(x, y + center,
                          TRON_CELL_SIZE / 2,
                          TRON_TRAIL_THICKNESS, color);
        else if (next_dx > 0)
            DrawRectangle(x + TRON_CELL_SIZE / 2, y + center,
                          TRON_CELL_SIZE / 2,
                          TRON_TRAIL_THICKNESS, color);
        else if (next_dy < 0)
            DrawRectangle(x + center, y,
                          TRON_TRAIL_THICKNESS,
                          TRON_CELL_SIZE / 2, color);
        else if (next_dy > 0)
            DrawRectangle(x + center, y + TRON_CELL_SIZE / 2,
                          TRON_TRAIL_THICKNESS,
                          TRON_CELL_SIZE / 2, color);
    }
    /* 2. Draw the cycle head on top of the trail. */

    float x = cycle->segments.points[cycle->head].posX;
    float y = cycle->segments.points[cycle->head].posY;

    if (has_moved) {
        int index_before_head = (cycle->head - 1 + cycle->capacity) % cycle->capacity;
        float progress = Clamp(cycle_move_timer/cycle_move_interval, 0.0f, 1.0f);
        x = Lerp(cycle->segments.points[index_before_head].posX, x, progress);
        y = Lerp(cycle->segments.points[index_before_head].posY, y, progress);
    }

    x = offset_x + x * TRON_CELL_SIZE;
    y = offset_y + y * TRON_CELL_SIZE;

    Rectangle destination_pos = {
        x + TRON_CELL_SIZE / 2,
        y + TRON_CELL_SIZE / 2,
        TRON_CELL_SIZE * 2,
        TRON_CELL_SIZE * 2
    };

    float rotation = atan2f((float)dy, (float)dx) * (180.0f / PI) + 90.0f;

    renderer_draw_texture_region(
        manager,
        cycle_texture,
        source_texture,
        destination_pos,
        cycle_origin,
        rotation
    );
}

void tron_render_game(const EngineContext *engine, tron_runtime *runtime) {
    int board_width = TRON_WIDTH * TRON_CELL_SIZE;
    int board_height = TRON_HEIGHT * TRON_CELL_SIZE;

    int offset_x = (GetScreenWidth() - board_width) / 2;
    int offset_y = (GetScreenHeight() - board_height) / 2;

    DrawText("DA PAU TRON", 45, 60, 30, SKYBLUE);

    DrawText(TextFormat("LEVEL: %d - %s", runtime->level, get_level_name(runtime->level)), 45, 90, 20, GOLD);

    DrawText(
        runtime->toggle_turbo ? "TURBO: ON" : "TURBO: OFF",
        45, 120, 18, runtime->toggle_turbo ? GREEN : GRAY
    );

    DrawRectangle(
        offset_x - 3,
        offset_y - 3,
        board_width + 6,
        board_height + 6,
        DARKGRAY
    );

    DrawRectangle(
        offset_x,
        offset_y,
        board_width,
        board_height,
        (Color){10, 14, 28, 255}
    );
    // Vertical grid lines
    Color grid_color = (Color){30, 35, 4S0, 255};
    for (int x = 0; x <= TRON_WIDTH; x++) {
        int line_x = offset_x + x * TRON_CELL_SIZE;

        DrawLine(
            line_x,
            offset_y,
            line_x,
            offset_y + board_height,
            grid_color
        );
    }

    // Horizontal grid lines
    for (int y = 0; y <= TRON_HEIGHT; y++) {
        int line_y = offset_y + y * TRON_CELL_SIZE;

        DrawLine(
            offset_x,
            line_y,
            offset_x + board_width,
            line_y,
            grid_color
        );
    }
    Vector2 cycle_origin = {
        TRON_CELL_SIZE,
        TRON_CELL_SIZE
    };

    Rectangle source_texture = {
        0, 0, 128, 128
    };

    /* 1. Draw enemies first. */
    int visible_enemies = runtime->view_enemies.enemy_amt;

    if (visible_enemies > TRON_MAX_ENEMIES)
        visible_enemies = TRON_MAX_ENEMIES;

    for (int i = 0; i < visible_enemies; i++) {
        Point default_direction = {0, 1};

        Point enemy_direction = get_cycle_direction(&runtime->view_enemies.enemy[i], &default_direction);

        if (runtime->view_enemies.enemy[i].alive) {
            draw_cycle(
                engine->assets,
                &runtime->view_enemies.enemy[i],
                enemy_direction,
                ENEMY_COLORS[i],
                runtime->resources.enemy_texture,
                cycle_origin,
                source_texture,
                offset_x,
                offset_y,
                runtime->enemy_move_timer,
                runtime->enemy_move_interval,
                runtime->enemy_has_moved
            );
        } else if (runtime->view_enemies.isExploding[i]) {
            Rectangle source;
            if (animation_player_get_source(&runtime->enemy_explosion_player[i], &source) == ANIM_SUCCESSFUL_SOURCE) {
                renderer_draw_texture_region(
                    engine->assets,
                    runtime->resources.explosion_texture,
                    source,
                    (Rectangle){
                        offset_x +runtime->view_enemies.enemy[i].segments.points[runtime->view_enemies.enemy[i].head].posX * TRON_CELL_SIZE,
                        offset_y + runtime->view_enemies.enemy[i].segments.points[runtime->view_enemies.enemy[i].head].posY * TRON_CELL_SIZE,
                        TRON_CELL_SIZE*5,
                        TRON_CELL_SIZE*5
                    },
                    (Vector2){24, 24},
                    0.0f
                );
            }
        }

    }

    /* 2. Draw player on top. */
    if (runtime->player.alive) {
        draw_cycle(
            engine->assets,
            &runtime->player,
            grid_dir_to_point(runtime->last_dir_input),
            SKYBLUE,
            runtime->resources.player_texture,
            cycle_origin,
            source_texture,
            offset_x,
            offset_y,
            runtime->move_timer,
            runtime->move_interval,
            runtime->has_moved
        );
    } else {
            Rectangle source;
            if (animation_player_get_source(&runtime->player_explosion_player, &source) == ANIM_SUCCESSFUL_SOURCE) {
                renderer_draw_texture_region(
                    engine->assets,
                    runtime->resources.explosion_texture,
                    source,
                    (Rectangle){offset_x + runtime->player.segments.points[runtime->player.head].posX * TRON_CELL_SIZE,
                        offset_y + runtime->player.segments.points[runtime->player.head].posY * TRON_CELL_SIZE,
                        TRON_CELL_SIZE*5, TRON_CELL_SIZE*5
                    },
                    (Vector2){24, 24},
                    0.0f
                );
            }
        }

    if (runtime->level_starting) {
        const char *intro = get_level_name(runtime->level);
        int width = MeasureText(intro, 40);

        DrawText(
            intro,
            (GetScreenWidth() - width) / 2,
            GetScreenHeight() / 2,
            40,
            RAYWHITE
        );
    }

    DrawText(
        TextFormat("Attempt No: %d", runtime->attempt_number),
        45, 200, 20, WHITE
    );

    DrawText(
        "WASD / ARROWS: MOVE     E: TURBO     ESC: MENU",
        30, GetScreenHeight() - 52, 18, GRAY
    );
    if (runtime->game_over || runtime->is_playing_win_sfx) {
        DrawRectangle(offset_x, offset_y, board_width, board_height, Fade(BLACK, 0.72f));
        const char *msg1 = "GAME OVER!";
        Color msg_color = RED;
        if (runtime->is_playing_win_sfx) {
            msg1 = "YOU WIN! COMING UP NEXT...";
            msg_color = GREEN;
        } else if (!runtime->is_playing_lose_sfx){
            const char *msg2 = "PRESS ENTER / SPACE TO GO AGAIN";
            int w2 = MeasureText(msg2, 18);
            int x2 = offset_x + (board_width - w2) / 2;
            DrawText(msg2, x2, offset_y + board_height / 2 + 18, 18, WHITE);
        }
        int w1 = MeasureText(msg1, 36);
        int x1 = offset_x + (board_width - w1) / 2;
        DrawText(msg1, x1, offset_y + board_height / 2 - 30, 36, msg_color);
    }
}
