/**
 * @file game_input.h
 * @brief Defines the shared game input structure.
 *
 * Provides an input representation that allows individual game
 * modules to process user input independently of the input backend.
 */

#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include <stdbool.h>

/**
 * @brief Stores the input state received during a game frame.
 *
 * Provides a platform-independent input snapshot so that game
 * modules do not need to directly access Raylib's keyboard API.
 */
typedef struct {
    bool up_held;      /**< Whether the up direction is being held. */
    bool down_held;    /**< Whether the down direction is being held. */
    bool left_held;    /**< Whether the left direction is being held. */
    bool right_held;   /**< Whether the right direction is being held. */

    bool up_pressed;    /**< Whether up was newly pressed this frame. */
    bool down_pressed;  /**< Whether down was newly pressed this frame. */
    bool left_pressed;  /**< Whether left was newly pressed this frame. */
    bool right_pressed; /**< Whether right was newly pressed this frame. */

    bool confirm; /**< Whether the confirm key was pressed. */
    bool back;    /**< Whether the back key was pressed. */
    bool pause;
    bool quit;    /**< Whether the quit key was pressed. */
    bool action;  /**< Whether the action key was pressed. */

    float mouse_x;
    float mouse_y;

    float scroll_x;
    float scroll_y;

    bool mouse_left_down;
    bool mouse_left_pressed;
} GameInput;

#endif // GAME_INPUT_H
