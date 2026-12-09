#ifndef FROGGER_INTERNAL_H_INCLUDED
#define FROGGER_INTERNAL_H_INCLUDED

#include <stdbool.h>
#include <stdint.h>
#include "engine/core/game_types.h"
#include "engine/resources/resource_group_manager.h"
#include "engine/assets/asset_manager.h"
#include "engine/assets/texture.h"
#include "engine/input/movement.h"

#define FROGGER_COLS 15

#define FROGGER_VISIBLE_ROWS 14

#define FROGGER_BUFFER_ROWS 24

#define FROGGER_MAX_LANE_OBJECTS 4

#define FROGGER_INPUT_BUFFER_SIZE 3

typedef enum : uint8_t {
    LANE_SIDEWALK,
    LANE_KALSADA,
    LANE_BAHA
} LaneType;

typedef enum ObjectKind : uint8_t {
    OBJ_MOTOR,
    OBJ_TRICYCLE,
    OBJ_JEEPNEY,
    OBJ_BUS,
    OBJ_PLANK
} ObjectKind;

typedef enum : uint8_t {
    DEATH_NONE,
    DEATH_NASAGASAAN,
    DEATH_NALUNOD,
    DEATH_NADAPA
} DeathReason;

typedef enum : uint8_t {
    PICKUP_NONE,
    PICKUP_KWEKKWEK,
    PICKUP_FISHBALL
} PickupType;

typedef struct {
    float x;
    float width;
    ObjectKind kind;
    uint8_t color_idx;
} LaneObject;

typedef struct StreetRow {
    int world_row;
    float speed;

    int pickup_col;
    LaneObject objects[FROGGER_MAX_LANE_OBJECTS];
    int object_count;

    // Bit N marks whether sidewalk column N is blocked.
    uint16_t blocked_cols;

    LaneType type;
    PickupType pickup_type;
} StreetRow;

// Handles for the textures stored under assets/frogger/.
typedef struct {
    TextureHandle sidewalk;
    TextureHandle road;
    TextureHandle water;
    TextureHandle barrier;
    TextureHandle plank;
    TextureHandle motor_green;
    TextureHandle tricycle_gold;
    TextureHandle cat;
    TextureHandle jeepney;
    TextureHandle bus;
    TextureHandle fishball;
    TextureHandle kwekkwek;
} FroggerSprites;

typedef struct frogger_runtime {
    Point player;
    float player_float_x;
    float hop_ease_timer;
    float hop_ease_duration;
    float hop_offset_x;
    float hop_offset_y;
    float camera_row;
    float scroll_speed;
    float kwekkwek_timer;
    float fishball_timer;
    float buff_cooldown_timer;
    float buff_window_timer;
    float buff_spawn_trigger;

    ResourceGroupHandle asset_group;
    FroggerSprites sprites;
    unsigned int missing_sprites;
    const char *first_missing_sprite;
    const char *popup_text;
    float popup_timer;
    int highest_generated_row;
    int score;
    int current_hi_score;
    int16_t active_pickup_row;
    int16_t active_pickup_col;
    GridDirection input_buffer[FROGGER_INPUT_BUFFER_SIZE];
    uint8_t buffered_amt;
    PickupType active_pickup_type;
    DeathReason death_reason;
    bool game_over;
    bool buff_window_active;

    // Recycled row slots for the endless scrolling world.
    StreetRow rows[FROGGER_BUFFER_ROWS];
} frogger_runtime;

static inline bool street_row_is_blocked(const StreetRow *row, int col) {
    return col >= 0 && col < FROGGER_COLS && (row->blocked_cols & (uint16_t)(1u << col)) != 0;
}

static inline void street_row_set_blocked(StreetRow *row, int col) {
    if (col >= 0 && col < FROGGER_COLS) {
        row->blocked_cols |= (uint16_t)(1u << col);
    }
}

#endif
