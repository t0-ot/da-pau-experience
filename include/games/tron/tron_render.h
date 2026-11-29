/**
 * @file tron_render.h
 * @brief Raylib rendering interface for Tron.
 */

#ifndef TRON_RENDER_H
#define TRON_RENDER_H

#include "engine/entity.h"

/**
 * @brief Draws the Tron game scene.
 *
 * Renders the player, enemy lightcycles, and current level information.
 *
 * @param manager Asset manager used to resolve textures.
 * @param cycle_texture Player lightcycle texture handle.
 * @param enemy_cycle_texture Enemy lightcycle texture handle.
 * @param player Player's lightcycle and trail.
 * @param last_dir_input Player's current direction.
 * @param enemies Array of enemy lightcycles.
 * @param enemy_count Number of enemies to render.
 * @param level Current level number.
 * @param level_starting Whether the level introduction is active.
 * @param turbo Whether the player is using turbo movement.
 * @param attempt_no Current attempt number.
 */
void tron_render_game(
    const AssetManager *manager,
    TextureHandle cycle_texture,
    TextureHandle enemy_cycle_texture,
    const Segmented_entity *player,
    const Point *last_dir_input,
    const Segmented_entity enemies[],
    int enemy_count,
    int level,
    int level_starting,
    int turbo,
    int attempt_no
);

#endif // TRON_RENDER_H
