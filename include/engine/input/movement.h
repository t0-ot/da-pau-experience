/**
 * @file movement.h
 * @brief Declares shared grid-direction buffering utilities.
 */

#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <stdbool.h>
#include <stdint.h>
#include "engine/core/game_types.h"
#include "engine/core/game_input.h"

typedef enum : uint8_t {
    DIR_NONE  = 0,
    DIR_UP    = 1,
    DIR_DOWN  = 2,
    DIR_LEFT  = 3,
    DIR_RIGHT = 4,
    DIR_COUNT = 5
} GridDirection;

/**
 * @brief Translates a GridDirection into a {posX, posY} grid delta.
 * @param dir Cardinal grid direction to convert.
 * @return Unit vector Point corresponding to dir, or {0, 0} for DIR_NONE/invalid.
 */
Point grid_dir_to_point(GridDirection dir);

/**
 * @brief Queues directional input as grid movement.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 * @param max_buffer_amt Maximum number of directions the buffer can hold.
 * @return true if a direction was queued.
 */
bool grid_movement_handler(GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt);

/**
 * @brief Queues directional input while preventing duplicate consecutive directions.
 * @param target Current movement direction.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 * @param max_buffer_amt Maximum number of directions the buffer can hold.
 * @return true if a direction was queued.
 */
bool latch_movement_handler(const GridDirection *target, GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt);

/**
 * @brief Queues directional input while disallowing reverse directions.
 * @param target Current movement direction.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 * @param max_buffer_amt Maximum number of directions the buffer can hold.
 */
void latch_movement_no_reversal(const GridDirection *target, GridDirection *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt);

/**
 * @brief Applies and removes the oldest queued direction.
 * @param target Current direction, replaced when a buffered direction exists.
 * @param buffer Direction buffer to consume.
 * @param buffer_amt Number of queued directions, updated by the function.
 * @return true if a buffered direction was applied.
 */
bool consume_buffer_input(GridDirection *target, GridDirection *buffer, uint8_t *buffer_amt);

/**
 * @brief Checks whether the input snapshot contains directional input.
 * @param input Input snapshot to inspect.
 * @return true if at least one direction is active.
 */
bool has_directional_input(const GameInput *input);

#endif // MOVEMENT_H
