/**
 * @file animation.h
 * @brief Defines animation clips, playback state, and animation operations.
 */

#ifndef ANIMATION_H
#define ANIMATION_H

#include <stdbool.h>
#include <stdint.h>
#include "raylib.h"

/**
 * @brief Status codes returned by animation operations.
 */
typedef enum : uint8_t {
    ANIM_INVALID_ARGUMENTS, /**< One or more arguments are invalid. */
    ANIM_INVALID_CLIP, /**< The clip data is invalid. */
    ANIM_CLIP_SUCCESSFUL_INIT, /**< Clip initialization succeeded. */
    ANIM_PLAYER_SUCCESSFUL_INIT, /**< Player initialization succeeded. */
    ANIM_SUCCESSFUL_UPDATE, /**< Playback update succeeded. */
    ANIM_SUCCESSFUL_SOURCE /**< Current source rectangle was retrieved. */
} AnimationResult;

/**
 * @brief Playback behavior for an animation clip.
 */
typedef enum : uint8_t {
    ANIMATION_PLAY_ONCE, /**< Stop at the final frame. */
    ANIMATION_LOOP /**< Restart playback after the final frame. */
} animation_playback_mode;

/**
 * @brief Describes the frame layout and playback behavior of an animation.
 */
typedef struct {
    float frame_duration; /**< Playback time for each frame, in seconds. */

    int start_x; /**< X coordinate of the first frame in the spritesheet. */
    int start_y; /**< Y coordinate of the first frame in the spritesheet. */

    uint16_t frame_count; /**< Number of frames in the clip. */

    uint16_t sprite_columns; /**< Number of frames per spritesheet row. */
    uint16_t sprite_rows; /**< Number of rows in the spritesheet. */

    uint16_t frame_width; /**< Width of each frame in pixels. */
    uint16_t frame_height; /**< Height of each frame in pixels. */

    animation_playback_mode playback_mode; /**< Whether playback loops or stops. */
} animation_clip;

/**
 * @brief Runtime playback state for an animation clip.
 */
typedef struct {
    const animation_clip *clip; /**< Clip being played; not owned by the player. */
    float elapsed_time; /**< Time accumulated in the current playback. */
    uint16_t current_frame; /**< Index of the currently displayed frame. */
    bool is_playing; /**< Whether playback is active. */
    bool is_finished; /**< Whether a non-looping clip has completed. */
} animation_player;

/**
 * @brief Initializes an animation clip from spritesheet parameters.
 * @param clip Clip to initialize.
 * @param start_x X coordinate of the first frame.
 * @param start_y Y coordinate of the first frame.
 * @param frame_count Number of frames in the clip.
 * @param sprite_columns Number of frames per spritesheet row.
 * @param sprite_rows Number of frames per spritesheet column.
 * @param frame_width Frame width in pixels.
 * @param frame_height Frame height in pixels.
 * @param frame_duration Duration of each frame in seconds.
 * @param playback_mode Looping or one-shot playback.
 * @return An AnimationResult describing success or invalid input.
 */
AnimationResult animation_clip_init(
    animation_clip *clip,
    int start_x,
    int start_y,
    int frame_count,
    int sprite_columns,
    int sprite_rows,
    int frame_width,
    int frame_height,
    float frame_duration,
    animation_playback_mode playback_mode
);

/**
 * @brief Initializes a playback state for a clip.
 * @param player Player state to initialize.
 * @param clip Clip to play; it must outlive the player.
 * @return An AnimationResult describing success or invalid input.
 */
AnimationResult animation_player_init(animation_player *player, const animation_clip *clip);

/**
 * @brief Gets the source rectangle for the player's current frame.
 * @param player Player whose current frame is queried.
 * @param source_coordinates Receives the spritesheet source rectangle.
 * @return An AnimationResult describing success or invalid state.
 */
AnimationResult animation_player_get_source(const animation_player *player, Rectangle *source_coordinates);

/**
 * @brief Starts or resumes animation playback.
 * @param player Player to start.
 */
void animation_player_play(animation_player *player);

/**
 * @brief Pauses animation playback without resetting its position.
 * @param player Player to pause.
 */
void animation_player_pause(animation_player *player);

/**
 * @brief Resets playback to the first frame and stops it.
 * @param player Player to reset.
 */
void animation_player_reset(animation_player *player);

/**
 * @brief Advances playback by an elapsed time interval.
 * @param player Player to update.
 * @param delta_time Elapsed time in seconds.
 * @return An AnimationResult describing success or invalid state.
 */
AnimationResult animation_player_update(animation_player *player, float delta_time);

#endif // ANIMATION_H
