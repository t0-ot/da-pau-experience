/**
 * @file frogger_logic.h
 * @brief Declares Frogger gameplay initialization, updates, and row queries.
 */

#ifndef FROGGER_LOGIC_H_INCLUDED
#define FROGGER_LOGIC_H_INCLUDED

#include "engine/core/game_input.h"

typedef struct frogger_runtime frogger_runtime;
typedef struct StreetRow StreetRow;

/**
 * @brief Initializes the gameplay state for a Frogger session.
 * @param runtime Runtime state to initialize.
 */
void frogger_init_state(frogger_runtime *runtime);

/**
 * @brief Advances Frogger gameplay by one input/time step.
 * @param runtime Runtime state to update.
 * @param input Input snapshot for the current frame.
 * @param delta_time Elapsed frame time in seconds.
 */
void frogger_update_logic(
    frogger_runtime *runtime,
    const GameInput *input,
    float delta_time
);

/** @brief Looks up a generated street row by its world-space index. */
const StreetRow *frogger_get_row(const frogger_runtime *runtime, int world_row);
#endif // FROGGER_LOGIC_H_INCLUDED
