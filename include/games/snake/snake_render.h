
/**
 * @file snake_render.h
 * @brief Raylib rendering interface for Snake.
 */

#ifndef SNAKE_RENDER_H
#define SNAKE_RENDER_H

#include "engine/entity.h"
#include "engine/core/engine_context.h"
#include "games/snake/snake_internal.h"
#include "games/snake/snake_logic.h"

/**
 * @brief Draws the Snake game scene.
 *
 * @param snake_data Snake runtime state to render.
 * @param engine Engine context providing shared rendering resources.
 */
void snake_render_game(snake_runtime *snake_data, const EngineContext *engine);

#endif // SNAKE_RENDER_H
