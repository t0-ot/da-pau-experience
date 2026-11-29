/**
 * @file frogger_internal.h
 * @brief Defines Frogger gameplay state, lane data, and constants.
 */

#ifndef FROGGER_INTERNAL_H_INCLUDED
#define FROGGER_INTERNAL_H_INCLUDED

#include <stdbool.h>
#include <stdint.h>
#include "engine/core/game_types.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"
#include "engine/assets/texture.h"
#include "engine/animation/animation.h"
#include "engine/input/movement.h"

/** @brief Number of columns in the Frogger playfield. */
#define FROGGER_COLS 15
/** @brief Number of rows visible in the Frogger playfield. */
#define FROGGER_VISIBLE_ROWS 14
/** @brief Number of rows retained in the scrolling row buffer. */
#define FROGGER_BUFFER_ROWS 24
/** @brief Maximum moving objects stored in one lane. */
#define FROGGER_MAX_LANE_OBJECTS 4
/** @brief Maximum number of buffered player directions. */
#define FROGGER_INPUT_BUFFER_SIZE 3

/** @brief Terrain category used by generated street rows. */
typedef enum : uint8_t {
    LANE_SIDEWALK, /**< Safe sidewalk row. */
    LANE_KALSADA, /**< Road row containing vehicles. */
    LANE_BAHA /**< Flooded row containing moving planks. */
} LaneType;

/** @brief Kind of moving object that can occupy a lane. */
typedef enum ObjectKind : uint8_t {
    OBJ_MOTOR, /**< Motorcycle obstacle. */
    OBJ_TRICYCLE, /**< Tricycle obstacle. */
    OBJ_JEEPNEY, /**< Jeepney obstacle. */
    OBJ_BUS, /**< Bus obstacle. */
    OBJ_PLANK /**< Rideable plank in a flooded lane. */
} ObjectKind;

/** @brief Reason the Frogger player lost a life. */
typedef enum : uint8_t {
    DEATH_NONE, /**< No death is active. */
    DEATH_NASAGASAAN, /**< Player collided with a road vehicle. */
    DEATH_NALUNOD, /**< Player fell into water. */
    DEATH_NADAPA /**< Player died for another gameplay reason. */
} DeathReason;

/** @brief Type of collectible pickup in a street row. */
typedef enum : uint8_t {
    PICKUP_NONE, /**< No pickup is present. */
    PICKUP_KWEKKWEK, /**< Kwekkwek collectible. */
    PICKUP_FISHBALL /**< Fishball collectible. */
} PickupType;

/** @brief Moving or rideable object within a street row. */
typedef struct {
    float x; /**< Horizontal position in grid-cell units. */
    float width; /**< Object width in grid-cell units. */
    ObjectKind kind; /**< Object category. */
    uint8_t color_idx; /**< Palette index used when drawing the object. */
} LaneObject;

/** @brief Generated terrain and objects for one world row. */
typedef struct StreetRow {
    int world_row; /**< Absolute row index in the scrolling world. */
    float speed; /**< Horizontal object speed in cells per second. */

    int pickup_col; /**< Pickup column, or an invalid index when absent. */
    LaneObject objects[FROGGER_MAX_LANE_OBJECTS]; /**< Moving objects in the row. */
    int object_count; /**< Number of active entries in objects. */

    uint16_t blocked_cols; /**< Bitmask of columns blocked by fixed terrain. */

    LaneType type; /**< Terrain category for this row. */
    PickupType pickup_type;
} StreetRow;

/** @brief Mutable runtime state for one Frogger session. */

typedef struct frogger_runtime {
    Point player; /**< Player's current grid position. */
    float player_float_x; /**< Interpolated horizontal position for drawing. */
    Point input_buffer[FROGGER_INPUT_BUFFER_SIZE]; /**< Queued movement directions. */

    ResourceGroupHandle asset_group; /**< Group owning this session's textures. */
    TextureHandle player_tex; /**< Player sprite texture. */
    TextureHandle vehicle_tex; /**< Vehicle and plank spritesheet. */

    /* Small fields occupying otherwise unused alignment space. */
    uint8_t buffered_amt; /**< Number of directions currently queued. */
    bool has_player_sprite; /**< Whether the player texture loaded successfully. */
    bool has_vehicle_sprite; /**< Whether the vehicle texture loaded successfully. */
    bool buff_window_active; /**< Whether a buff window is currently active. */

    animation_clip hop_clip; /**< Player hopping animation definition. */
    animation_player hop_anim; /**< Player hopping animation playback state. */
    float hop_ease_timer; /**< Time elapsed in the current hop interpolation. */
    float hop_ease_duration; /**< Duration of a hop interpolation in seconds. */

    float camera_row; /**< Current camera offset in world rows. */
    float scroll_speed; /**< Camera movement speed in rows per second. */

    float kwekkwek_timer; /**< Time until the next kwekkwek spawn. */
    float fishball_timer; /**< Time until the next fishball spawn. */
    float buff_cooldown_timer; /**< Time remaining before another buff can activate. */
    float buff_window_timer; /**< Remaining duration of the active buff window. */
    float buff_spawn_trigger; /**< Progress threshold for spawning a buff. */

    int active_pickup_row; /**< World row of the active pickup. */
    int active_pickup_col; /**< Column of the active pickup. */
    float popup_timer; /**< Remaining popup display time. */

    int score; /**< Current session score. */
    int current_hi_score; /**< Best score loaded or achieved so far. */
    int highest_generated_row; /**< Highest world row generated so far. */

    /* Additional small fields grouped before the pointer. */
    bool game_over; /**< Whether the session is in its game-over state. */
    PickupType active_pickup_type; /**< Type of currently collected pickup. */
    DeathReason death_reason; /**< Cause associated with the current death state. */

    const char *popup_text; /**< Text displayed by the current popup. */

    StreetRow rows[FROGGER_BUFFER_ROWS]; /**< Ring buffer of generated rows. */

} frogger_runtime;


/** @brief Checks whether a column is blocked in a street row. */
static inline bool street_row_is_blocked(const StreetRow *row, int col) {
    return col >= 0 && col < FROGGER_COLS && (row->blocked_cols & (uint16_t)(1u << col)) != 0;
}

/** @brief Marks a column as blocked in a street row. */
static inline void street_row_set_blocked(StreetRow *row, int col) {
    if (col >= 0 && col < FROGGER_COLS) {
        row->blocked_cols |= (uint16_t)(1u << col);
    }
}

#endif /* FROGGER_INTERNAL_H_INCLUDED */
