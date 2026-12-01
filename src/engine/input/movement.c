#include "engine/input/movement.h"
#include "engine/core/game_types.h"

bool grid_movement_handler(Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    int dx = 0, dy = 0;

    if (input->up_pressed)    dy = -1;
    if (input->down_pressed)  dy = 1;
    if (input->left_pressed)  dx = -1;
    if (input->right_pressed) dx = 1;

    if (dx == 0 && dy == 0) return false;
    if (dx != 0 && dy != 0) dx = 0;

    if (*buffered_amt < max_buffer_amt) {
        buffer[*buffered_amt] = (Point){dx, dy};
        (*buffered_amt)++;
    }
    return true;
}

// cppcheck-suppress staticFunction
// Intentionally non-static: this handler will be called from other modules.
bool latch_movement_handler(const Point *target, Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    int dx = 0, dy = 0;

    if (input->up_pressed)    dy = -1;
    if (input->down_pressed)  dy = 1;
    if (input->left_pressed)  dx = -1;
    if (input->right_pressed) dx = 1;

    if (dx == 0 && dy == 0) return false;
    if (dx != 0 && dy != 0) dx = 0;

    Point reference_direction;
    if (*buffered_amt > 0)
        reference_direction = buffer[*buffered_amt-1];
    else
        reference_direction = *target;

    bool is_same_dir = (dx == reference_direction.posX && dy == reference_direction.posY);

    if (is_same_dir)
        return false;

    if (*buffered_amt < max_buffer_amt) {
        buffer[*buffered_amt] = (Point){dx, dy};
        (*buffered_amt)++;
    }
    return true;
}

void latch_movement_no_reversal(const Point *target, Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    latch_movement_handler(target, buffer, input, buffered_amt, max_buffer_amt);

    bool is_reversing = false;
    if (*buffered_amt > 1)
        is_reversing = (buffer[*buffered_amt - 1].posX == -buffer[*buffered_amt - 2].posX && buffer[*buffered_amt - 1].posY == -buffer[*buffered_amt - 2].posY);
    else if (*buffered_amt == 1)
        is_reversing = (buffer[0].posX == -(target->posX) && buffer[0].posY == -(target->posY));

    if (is_reversing)
        (*buffered_amt)--;
}

bool consume_buffer_input(Point *target, Point *buffer, uint8_t *buffer_amt) {
    if (*buffer_amt == 0)
        return false;

    *target = *buffer;

    for (int i = 0; i < *buffer_amt-1; i++)
        buffer[i] = buffer[i+1];
    (*buffer_amt)--;
    return true;
}

bool has_directional_input(const GameInput *input) {
    if (input->up_pressed)
        return 1;
    if (input->down_pressed)
        return 1;
    if (input->left_pressed)
        return 1;
    if (input->right_pressed)
        return 1;
    return 0;
}
