#include "raylib.h"
#include "raymath.h"

#include "engine/input/movement.h"
#include "games/snake/snake_render.h"
#include "engine/core/engine_context.h"
#include "engine/renderer/renderer.h"
#include "engine/utils.h"

#define CELL_SIZE 30

static inline Vector2 grid_to_screen(int offset_x, int offset_y, float grid_x, float grid_y) {
    return (Vector2){
        (float)offset_x + grid_x * CELL_SIZE,
        (float)offset_y + grid_y * CELL_SIZE
    };
}

void snake_render_game(snake_runtime *snake_data, const EngineContext *engine) {
    int board_width = snake_data->play_width * CELL_SIZE;
    int board_height = snake_data->play_height * CELL_SIZE;

    int offset_x = 50;
    int offset_y = (GetScreenHeight() - board_height) / 2;


    DrawRectangle(offset_x - 3, offset_y - 3, board_width + 6, board_height + 6, DARKGRAY);

    int panel_x = offset_x + board_width + 50;
    DrawText("DA PAU SNAKE GAME", panel_x, offset_y + 7, 40, PINK);

    /* Draw a small decorative underline. */
    DrawLine(panel_x, offset_y+60, panel_x + MeasureText("DA PAU SNAKE GAME", 40), offset_y + 60, GOLD);

    DrawRectangle(panel_x, 150, 440, 200, DARKGRAY);
    DrawRectangle(panel_x+6, 150, 434, 200, (Color){20, 25, 30, 255});
    DrawText("STATISTICS", panel_x+20, 170, 30, GOLD);
    DrawText(TextFormat("SCORE: %d", snake_data->snake.segments.amt-2), panel_x+40, 240, 20, GOLD);

    DrawText( TextFormat("HI-SCORE: %d", snake_data->currentHiScore), panel_x+40, 270, 20, GOLD);

    DrawRectangle(offset_x, offset_y, board_width, board_height, (Color){20, 25, 30, 255});
    Color grid_color = (Color){40, 45, 50, 255};

    // Vertical grid lines
    for (int x = 0; x <= snake_data->play_width; x++) {
        int line_x = offset_x + x * CELL_SIZE;

        DrawLine(
            line_x,
            offset_y,
            line_x,
            offset_y + board_height,
            grid_color
        );
    }

    // Horizontal grid lines
    for (int y = 0; y <= snake_data->play_height; y++) {
        int line_y = offset_y + y * CELL_SIZE;

        DrawLine(
            offset_x,
            line_y,
            offset_x + board_width,
            line_y,
            grid_color
        );
    }
    /* Draw fruit. */
    for (int i = 0; i < snake_data->normalFruitSet.pointList.amt; i++) {
        Vector2 fruit_screen_coord = grid_to_screen(offset_x, offset_y, (float)snake_data->normalFruitSet.pointList.points[i].posX, (float)snake_data->normalFruitSet.pointList.points[i].posY);

        Rectangle source;
        if (animation_player_get_source(&snake_data->fruit_player, &source) == ANIM_SUCCESSFUL_SOURCE) {
            fruit_screen_coord.x -= 16;
            fruit_screen_coord.y -= 19;
            renderer_draw_texture_region(
                engine->assets,
                snake_data->resources.fruit_texture,
                source,
                (Rectangle){fruit_screen_coord.x, fruit_screen_coord.y, CELL_SIZE*2, CELL_SIZE*2},
                (Vector2){0, 0},
                0.0f
            );
        } else {
            fruit_screen_coord.x += 3.0f;
            fruit_screen_coord.y += 3.0f;
            DrawRectangleV(fruit_screen_coord, (Vector2){CELL_SIZE - 6, CELL_SIZE - 6}, RED);
        }
    }
    float progress = Clamp(snake_data->move_timer / snake_data->move_interval, 0.0f, 1.0f);

    for (int i = 0; i < snake_data->snake.segments.amt; i++) {
        int index = (snake_data->snake.tail + i) % snake_data->snake.capacity;

        float grid_x = (float)snake_data->snake.segments.points[index].posX;
        float grid_y = (float)snake_data->snake.segments.points[index].posY;

        if (snake_data->has_moved && !snake_data->game_over && !snake_data->has_won) {
            int previous_index = (index - 1 + snake_data->snake.capacity) % snake_data->snake.capacity;
            grid_x = Lerp(
                (float)snake_data->snake.segments.points[previous_index].posX,
                grid_x,
                progress
            );

            grid_y = Lerp(
                (float)snake_data->snake.segments.points[previous_index].posY,
                grid_y,
                progress
            );
        }

        Vector2 current = grid_to_screen(offset_x, offset_y, grid_x, grid_y);

        Color color = (index == snake_data->snake.head) ? LIME : DARKGREEN;

        /*Draw the snake segment*/
        DrawRectangleV(current, (Vector2){CELL_SIZE, CELL_SIZE}, color);
    }

    DrawText("WASD / ARROWS: MOVE     ESC: QUIT      Q: MENU", panel_x, 370, 18, GRAY);

    if (snake_data->game_over || snake_data->has_won) {
        DrawRectangle(offset_x, offset_y, board_width, board_height, Fade(BLACK, 0.72f));
        const char *msg1 = "GAME OVER!";
        Color msg_color = RED;
        if (snake_data->has_won) {
            msg1 = "CONGRATULATIONS YOU'VE WON!";
            msg_color = GREEN;
        }
        const char *msg2 = "PRESS ENTER / SPACE TO GO AGAIN";
        int w1 = MeasureText(msg1, 36);
        int w2 = MeasureText(msg2, 18);
        int x1 = offset_x + (board_width - w1) / 2;
        int x2 = offset_x + (board_width - w2) / 2;
        DrawText(msg1, x1, offset_y + board_height / 2 - 30, 36, msg_color);
        DrawText(msg2, x2, offset_y + board_height / 2 + 18, 18, WHITE);
    }

}
