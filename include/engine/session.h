/**
 * @file session.h
 * @brief Declares the game session management interface.
 *
 * Handles module initialization, execution, transitions,
 * and cleanup throughout the application lifecycle.
 */

#ifndef SESSION_H
#define SESSION_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "engine/core/game_input.h"

enum ModuleActionResult : uint8_t;
typedef enum ModuleActionResult ModuleActionResult;
typedef struct GameModule GameModule;
typedef struct EngineContext EngineContext;

/**
 * @brief Result codes returned when validating or activating a session module.
 */
typedef enum SessionResult : uint8_t {
    SESSION_SUCCESS, /**< Session operation completed successfully. */
    SESSION_ERROR_INVALID_SESSION, /**< Session or its engine context is invalid. */
    SESSION_ERROR_INVALID_MODULE, /**< Module or required callback is invalid. */
    SESSION_ERROR_INVALID_MODULE_STATE, /**< Module has no runtime state storage. */
    SESSION_ERROR_MODULE_ALLOCATION, /**< Runtime-state allocation failed. */
    SESSION_ERROR_MODULE_INITIALIZATION /**< Module initialization failed. */
} SessionResult;

/**
 * @brief Prints a session error to standard error.
 * @param result Session result to describe.
 */
void session_print_error(SessionResult result);

/**
 * @brief Holds the state of the currently active game session.
 *
 * The session manages the active game module, its allocated runtime
 * state, and whether the application should continue running.
 */
typedef struct {
    const GameModule *current_module; /**< Currently active game module. */
    void *current_state;              /**< Runtime state allocated for the active module. */
    EngineContext *engine;            /**< Shared engine services used by the session. */
} GameSession;

/**
 * @brief Initializes a game session.
 *
 * @param session Pointer to the session to initialize.
 * @param engine Shared engine services; the caller retains ownership.
 */
void session_init(GameSession *session, EngineContext *engine);

/**
 * @brief Switches the active game module.
 *
 * Allocates runtime state for the new module and releases the previous
 * module's resources and allocated state.
 *
 * @param session Pointer to the active session.
 * @param module Game module to activate.
 * @return true if the module was successfully activated, false otherwise.
 */
SessionResult session_set_module(
    GameSession *session,
    const GameModule *module
);

/**
 * @brief Runs the active game module's update and drawing loop.
 *
 * @param session Pointer to the active session.
 * @return The action returned by the active module or the session.
 */
ModuleActionResult session_update(GameSession *session, GameInput *input, float delta_time);

void session_draw(GameSession *session);

/**
 * @brief Releases the active module's resources and session state.
 *
 * @param session Pointer to the session to clean up.
 */
void session_cleanup(GameSession *session);

#endif // SESSION_H
