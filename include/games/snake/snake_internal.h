/**
 * @file snake_internal.h
 * @brief Defines Snake fruit data and per-session runtime state.
 */

#ifndef SNAKE_INTERNAL_H
#define SNAKE_INTERNAL_H
#include <stdint.h>
#include "engine/resources/resource_group_manager.h"
#include "engine/entity.h"
#include "engine/animation/animation.h"
#include "engine/assets/asset_manager.h"
#include "engine/audio/audio_manager.h"
#include "engine/input/movement.h"
#define MAX_INPUT_BUFFER 3

/**
 * @brief Stores the runtime state of a Snake game session.
 *
 * Contains the snake entity, fruit data, movement state,
 * score information, and play area dimensions.
 */

 /**
 * @brief Properties of the standard fruit.
 */
typedef struct {
    int8_t scoreAmt; /**< Number of segments added when the fruit is eaten. */
} defaultFruit;

typedef struct {
    const void *fruitType;
    void (*onEat)(const void *fruitType, Segmented_entity *snake, int *pending_growth);
} FruitSpec;

/**
 * @brief Stores fruit gameplay data and its positions.
 *
 * Rendering information is deliberately excluded.
 */
typedef struct {
    const FruitSpec *spec;
    Point_list       pointList;
} fruitData;

/**
 * @brief Resource handles owned by one Snake session.
 */
typedef struct {
    ResourceGroupHandle assets; /**< Group owning the session resources. */

    SoundHandle fruit_eat; /**< Sound played when fruit is collected. */
    TextureHandle fruit_texture; /**< Texture used to draw fruit. */
} snake_resources;

/** @brief Mutable runtime state for one Snake session. */
typedef struct snake_runtime {
    Segmented_entity snake; /**< The player's snake entity. */
    fruitData normalFruitSet; /**< Gameplay data and positions of active fruits. */
    float move_timer; /**< Time accumulated toward the next movement. */
    float move_interval; /**< Time required between successive movements. */
    int pending_growth;
    int play_width; /**< Width of the playable grid in cells. */

    snake_resources resources; /**< Audio and texture resources for this session. */
    animation_player fruit_player; /**< Fruit animation playback state. */
    float fruit_random_timer; /**< Time remaining before a random animation roll. */
    int currentHiScore; /**< Highest score achieved during this session. */
    int play_height; /**< Height of the playable grid in cells. */
    GridDirection last_dir_input; /**< Current movement direction of the snake. */
    GridDirection buffered_dir[MAX_INPUT_BUFFER]; /**< Directions queued for subsequent player movements. */
    uint8_t buffered_dir_amt; /**< Number of directions currently queued. */
    bool is_moving; /**< Whether the snake has started moving. */
    bool has_won;
    bool game_over;
    bool has_moved;

} snake_runtime;

#endif // SNAKE_INTERNAL_H
