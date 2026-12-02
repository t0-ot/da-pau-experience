#include "engine/input/movement.h"
#include <stddef.h>

static const Point DIR_TO_POINT[DIR_COUNT] = {
    [DIR_NONE]  = { .posX =  0, .posY =  0 },
    [DIR_UP]    = { .posX =  0, .posY = -1 },
    [DIR_DOWN]  = { .posX =  0, .posY =  1 },
    [DIR_LEFT]  = { .posX = -1, .posY =  0 },
    [DIR_RIGHT] = { .posX =  1, .posY =  0 },
};

static const GridDirection OPPOSITE_DIR[DIR_COUNT] = {
    [DIR_NONE]  = DIR_NONE,
    [DIR_UP]    = DIR_DOWN,
    [DIR_DOWN]  = DIR_UP,
    [DIR_LEFT]  = DIR_RIGHT,
    [DIR_RIGHT] = DIR_LEFT,
};

static GridDirection parse_input_direction(const GameInput *input) {
    if (input == NULL)
        return DIR_NONE;

    int dx = 0, dy = 0;

    if (input->up_pressed)    dy = -1;
    if (input->down_pressed)  dy =  1;
    if (input->left_pressed)  dx = -1;
    if (input->right_pressed) dx =  1;

    /* Preserve exact original axis cancellation & vertical priority */
    if (dx == 0 && dy == 0) return DIR_NONE;
    if (dx != 0 && dy != 0) dx = 0;

    if (dy < 0) return DIR_UP;
    if (dy > 0) return DIR_DOWN;
    if (dx < 0) return DIR_LEFT;
    return DIR_RIGHT;
}

Point grid_dir_to_point(GridDirection dir) {
    if (dir >= DIR_COUNT)
        return DIR_TO_POINT[DIR_NONE];
    return DIR_TO_POINT[dir];
}

bool grid_movement_handler(GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    if (buffer == NULL || buffered_amt == NULL)
        return false;

    GridDirection dir = parse_input_direction(input);
    if (dir == DIR_NONE)
        return false;

    if (*buffered_amt < max_buffer_amt) {
        buffer[*buffered_amt] = dir;
        (*buffered_amt)++;
    }
    return true;
}

// cppcheck-suppress staticFunction
// Intentionally non-static: this handler will be called from other modules.
bool latch_movement_handler(const GridDirection *target, GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    if (target == NULL || buffer == NULL || buffered_amt == NULL)
        return false;

    GridDirection dir = parse_input_direction(input);
    if (dir == DIR_NONE)
        return false;

    GridDirection reference_direction = (*buffered_amt > 0) ? buffer[*buffered_amt - 1] : *target;

    if (dir == reference_direction)
        return false;

    if (*buffered_amt < max_buffer_amt) {
        buffer[*buffered_amt] = dir;
        (*buffered_amt)++;
    }
    return true;
}

void latch_movement_no_reversal(const GridDirection *target, GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt) {
    if (!latch_movement_handler(target, buffer, input, buffered_amt, max_buffer_amt))
        return;

    GridDirection newest = buffer[*buffered_amt - 1];
    GridDirection previous = (*buffered_amt > 1) ? buffer[*buffered_amt - 2] : *target;

    if (previous < DIR_COUNT && OPPOSITE_DIR[previous] == newest)
        (*buffered_amt)--;
}

bool consume_buffer_input(GridDirection *target, GridDirection *buffer, uint8_t *buffer_amt) {
    if (target == NULL || buffer == NULL || buffer_amt == NULL || *buffer_amt == 0)
        return false;

    *target = buffer[0];

    for (uint8_t i = 0; i < *buffer_amt - 1; i++)
        buffer[i] = buffer[i + 1];
    (*buffer_amt)--;
    return true;
}

bool has_directional_input(const GameInput *input) {
    return input != NULL && (
        input->up_pressed ||
        input->down_pressed ||
        input->left_pressed ||
        input->right_pressed
    );
}
