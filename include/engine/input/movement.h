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

/**
 * @brief Queues directional input as grid movement.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 * @return true if a direction was queued.
 */
bool grid_movement_handler(Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_input);

/**
 * @brief Queues directional input while preventing an immediate reversal.
 * @param target Current movement direction.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 * @return true if a direction was queued.
 */
bool latch_movement_handler(const Point *target, Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt);

/**
 * @brief Queues directional input while disallowing reverse directions.
 * @param target Current movement direction.
 * @param buffer Direction buffer to update.
 * @param input Current input snapshot.
 * @param buffered_amt Number of queued directions, updated by the function.
 */
void latch_movement_no_reversal(const Point *target, Point *buffer, const GameInput *input, uint8_t *buffered_amt, uint8_t max_buffer_amt);

/**
 * @brief Applies and removes the oldest queued direction.
 * @param target Current direction, replaced when a buffered direction exists.
 * @param buffer Direction buffer to consume.
 * @param buffer_amt Number of queued directions, updated by the function.
 * @return true if a buffered direction was applied.
 */
bool consume_buffer_input(Point *target, Point *buffer, uint8_t *buffer_amt);

/**
 * @brief Checks whether the input snapshot contains directional input.
 * @param input Input snapshot to inspect.
 * @return true if at least one direction is active.
 */
bool has_directional_input(const GameInput *input);

#endif // MOVEMENT_H
