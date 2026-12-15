/**
 * @file game_module.h
 * @brief Declares the game module interface.
 *
 * Defines the common module structure and lifecycle callbacks
 * used by the application to manage individual games.
 */

#ifndef GAME_MODULE_H
#define GAME_MODULE_H

#include <stddef.h>
#include <stdint.h>
#include "game_input.h"
typedef struct EngineContext EngineContext;

/**
 * @brief Result of a game module initialization callback.
 */
typedef enum ModuleInitResult : uint8_t {
    MODULE_INIT_SUCCESS, /**< Module initialized successfully. */
    MODULE_INIT_ERROR_STATE_DATA, /**< Module state or required context is invalid. */
    MODULE_INIT_ERROR_ALLOCATION, /**< Module-owned memory allocation failed. */
    MODULE_INIT_ERROR_INITIALIZATION /**< Other module initialization failure. */
} ModuleInitResult;

/**
 * @brief Describes the result of a game module's update operation.
 */
typedef enum ModuleActionResult : uint8_t {
    MODULE_ACTION_CONTINUE, /**< Continue running the current module. */
    MODULE_ACTION_QUIT,     /**< Request termination of the application. */
    MODULE_ACTION_FINISHED, /**< Indicate that the current module has finished. */
    MODULE_ACTION_ERROR_ALLOCATION, /**< An update-time allocation failed. */
    MODULE_ACTION_ERROR, /**< An update-time operation failed. */
    MODULE_ACTION_REQUEST_SETTINGS,
    MODULE_ACTION_REQUEST_PAUSE
} ModuleActionResult;

/**
 * @brief Writes a module initialization failure to standard error.
 * @param result Initialization result to describe.
 * @param error_message Additional context, or NULL for no context.
 */
void module_print_init_error(ModuleInitResult result, const char *error_message);

/**
 * @brief Writes a module update failure to standard error.
 * @param result Action result to describe.
 */
void module_print_action_error(ModuleActionResult result);

/**
 * @brief Defines the lifecycle operations and state requirements of a game module.
 *
 * Each game module provides callbacks for initialization, updating,
 * rendering, and cleanup. The session manages the allocation of its state.
 */
typedef struct GameModule {
    /** @brief Size of the module's runtime state in bytes. */
    size_t state_size;

    /**
     * @brief Initializes the module's runtime state.
     * @param state Pointer to the allocated runtime state.
     */
    ModuleInitResult (*init)(void *state, EngineContext *engine);

    /**
     * @brief Updates the module's game logic.
     * @param state Pointer to the module's runtime state.
     * @param input Current input snapshot.
     * @param delta_time Time elapsed since the previous frame, in seconds.
     * @return The action indicating whether the module should continue,
     * finish, or quit the application.
     */
    ModuleActionResult (*update)(
        void *state,
        const GameInput *input,
        float delta_time,
        EngineContext *engine
    );

    /**
     * @brief Draws the current state of the module.
     * @param state Pointer to the module's runtime state.
     */
    void (*draw)(void *state, EngineContext *engine);

    /**
     * @brief Releases resources owned by the module's runtime state.
     * @param state Pointer to the module's runtime state.
     */
    void (*cleanup)(void *state, EngineContext *engine);

} GameModule;

#endif // GAME_MODULE_H
