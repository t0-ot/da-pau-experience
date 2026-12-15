#include "engine/input/input.h"

#include "raylib.h"

void input_init(void) {
    // Prevent Raylib from automatically closing on ESC.
    SetExitKey(KEY_NULL);
}

GameInput input_poll(void) {
    GameInput input = {0};

    input.up_held    = IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W);
    input.down_held  = IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S);
    input.left_held  = IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A);
    input.right_held = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);

    input.up_pressed    = IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W);
    input.down_pressed  = IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S);
    input.left_pressed  = IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A);
    input.right_pressed = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);

    input.confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    input.back    = IsKeyPressed(KEY_Q);
    input.pause = IsKeyPressed(KEY_ESCAPE);
    input.quit    = IsKeyPressed(KEY_GRAVE);
    input.action = IsKeyPressed(KEY_E) || IsKeyPressed(KEY_X);

    Vector2 mouse_position = GetMousePosition();
    input.mouse_x = mouse_position.x;
    input.mouse_y = mouse_position.y;

    Vector2 scroll_position = GetMouseWheelMoveV();
    input.scroll_x = scroll_position.x;
    input.scroll_y = scroll_position.y;

    input.mouse_left_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    input.mouse_left_pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    return input;
}
