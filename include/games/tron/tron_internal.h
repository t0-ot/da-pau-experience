/**
 * @file tron_internal.h
 * @brief Private runtime data for the Tron game.
 */

#ifndef TRON_INTERNAL_H
#define TRON_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>
#include "engine/entity.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/animation/animation.h"
#include "engine/assets/asset_manager.h"
#include "engine/audio/audio_manager.h"
#include "engine/input/movement.h"
#include "games/tron/tron_audio.h"

/** @brief Width of the Tron play area in grid cells. */
#define TRON_WIDTH 30

/** @brief Height of the Tron play area in grid cells. */
#define TRON_HEIGHT 30

#define MAX_INPUT_BUFFER 3
#define TRON_MAX_ENEMIES 3
#define NUMBER_OF_LIVES 3

/**
 * @brief Holds references to the Tron enemies.
 */
typedef struct Enemy_list {
    Segmented_entity *enemy; /**< Array of enemy entities. */
    uint8_t enemy_amt;           /**< Number of enemies in the array. */
    bool isExploding[TRON_MAX_ENEMIES];
} Enemy_list;


/**
 * @brief Resource handles owned by one Tron session.
 */
typedef struct {
    ResourceGroupHandle assets; /**< Group owning the session textures. */

    SoundHandle tron_winning_sfx;
    SoundHandle tron_losing_sfx;
    SoundHandle tron_dun_sfx;
    SoundHandle tron_explode_sfx;

    TextureHandle explosion_texture;
    TextureHandle player_texture; /**< Player lightcycle texture. */
    TextureHandle enemy_texture; /**< Enemy lightcycle texture. */

    TextureHandle life_indicator;
} tron_resources;

typedef struct {
    float y;
    float velocity_y;
    bool is_falling;
    bool is_removed;
    bool fall_started;
} life_indicator_motion;

/**
 * @brief Stores the runtime state of a Tron game session.
 */

typedef struct tron_runtime {
    Segmented_entity player; /**< Player's lightcycle and trail. */
    Segmented_entity enemy[TRON_MAX_ENEMIES]; /**< Enemy lightcycles and their trails. */
    tron_resources resources; /**< Resource group and textures for this session. */
    TronAudio audio; /**< Procedural lightcycle engine audio. */
    Enemy_list view_enemies; /**< Enemy collection used by game logic. */

    GridDirection last_dir_input; /**< Player's most recent movement direction. */

    bool toggle_turbo; /**< Whether turbo movement is enabled. */
    bool level_starting; /**< State indicating whether a level introduction is active. */

    uint8_t enemy_distracted; /**< Remaining duration of enemy distraction. */
    uint8_t buffered_dir_amt; /**< Whether a direction is currently queued. */
    GridDirection buffered_dir[MAX_INPUT_BUFFER]; /**< Direction queued for the next player movement. */
    int level; /**< Current level number. */
    int attempt_number; /**< Number of attempts made in the current run. */

    float enemy_move_timer; /**< Accumulated time since previous enemy move. */
    float enemy_move_interval; /**< Time required between enemy movements. */

    float move_timer; /**< Accumulated time since the previous movement. */
    float move_interval; /**< Time required between player movements. */
    float intro_timer; /**< Remaining duration of the level introduction. */
    float intro_cue_elapsed; /**< Elapsed time used to schedule startup sound hits. */
    uint8_t intro_cue_hit_count; /**< Number of startup sound hits already played. */
    animation_player enemy_explosion_player[TRON_MAX_ENEMIES];
    animation_player player_explosion_player;
    animation_player life_indicators[NUMBER_OF_LIVES];
    bool is_playing_win_sfx;
    bool is_playing_lose_sfx;
    bool game_over;
    bool intro_cue_triggered;
    bool enemy_just_died;
    bool play_explosion;
    bool has_moved;
    bool enemy_has_moved;
    uint8_t lives_left;
    float life_indicator_random_timer;
    bool player_died;
    life_indicator_motion life_motion[NUMBER_OF_LIVES];
} tron_runtime;

/** @brief Initial horizontal positions of the three enemies. */
static const int enemy_start_x[3] = {
    TRON_WIDTH / 4,
    TRON_WIDTH / 2,
    (TRON_WIDTH * 3) / 4
};

/** @brief Initial vertical positions of the three enemies. */
static const int enemy_start_y[3] = {5, 5, 5};

/** @brief Number of levels defined in the level_names array. */
#define LEVEL_COUNT 8

/** @brief Display names associated with each Tron level. */
extern const char *level_names[LEVEL_COUNT];


#endif // TRON_INTERNAL_H
