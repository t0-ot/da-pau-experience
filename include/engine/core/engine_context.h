/**
 * @file engine_context.h
 * @brief Defines shared engine services passed to game modules.
 */

#ifndef ENGINE_CONTEXT_H
#define ENGINE_CONTEXT_H

#include "rnd.h"

typedef struct UIManager UIManager;
typedef struct AssetManager AssetManager;
typedef struct AudioManager AudioManager;
typedef struct ResourceGroupManager ResourceGroupManager;

/**
 * @brief Provides access to shared engine services.
 *
 * The context references services owned and managed
 * by the application.
 */
typedef struct EngineContext {
    UIManager *ui;
    AssetManager *assets; /**< Shared texture asset manager. */
    AudioManager *audio; /**< Shared audio manager. */
    ResourceGroupManager *groups; /**< Shared resource-group manager. */

    rnd_pcg_t rng;
} EngineContext;

#endif // ENGINE_CONTEXT_H
