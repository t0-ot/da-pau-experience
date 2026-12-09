#ifndef FROGGER_INTERNAL_H_INCLUDED
#define FROGGER_INTERNAL_H_INCLUDED

#include <stdbool.h>
#include "engine/core/game_types.h"

#define FROGGER_COLS 15
#define FROGGER_VISIBLE_ROWS 14
#define FROGGER_BUFFER_ROWS 24
#define FROGGER_MAX_LANE_OBJECTS 4

/** @brief Terrain category for a generated row. */
typedef enum{
    Lane_sidewalk,
    Lane_kalsada,
    Lane_baha
} Lane_type;

/** @brief Kind of moving object in a lane. */
typedef enum{
    Obj_motor,
    Obj_tricycle,
    Obj_jeepney,
    Obj_plank
}Object_kind;

/** @brief Moving object placed in a lane. */
typedef struct{
    float x; /**< Horizontal position. */
    float width; /**< Object width. */
    Object_kind; /**< Object category. */
    int color_idx; /**< Palette index for rendering. */
}Lane_object;


/** @brief Generated road or water row. */
typedef struct{
    int world_row; /**< Absolute row index in the world. */
    Lane_type type; /**< Terrain category. */
    float speed; /**< Horizontal movement speed. */
    bool blocked_cols[FROGGER_COLS]; /**< Fixed blocked columns. */
    Lane_object objects[FROGGER_MAX_LANE_OBJECTS]; /**< Moving lane objects. */
    int object_count; /**< Number of active objects. */
} Street_row;


/** @brief Runtime data for the legacy Pacman Frogger module. */
typedef struct frogger_runtime{
    int player_col; /**< Player column. */
    int player_row; /**< Player world row. */
    float player_float_x; /**< Interpolated player horizontal position. */


    float camera_row; /**< Camera offset in world rows. */
    float scroll_speed; /**< Camera scroll rate. */

    int score; /**< Current score. */
    int current_hi_score; /**< Best score for this session. */
    bool game_over; /**< Whether the session has ended. */

    int highest_generated_row; /**< Highest row generated so far. */
    Street_riw rows[FROGGER_BUFFER_ROWS]
    }frogger_runtime;




#endif // FROGGER_INTERNAL_H_INCLUDED
