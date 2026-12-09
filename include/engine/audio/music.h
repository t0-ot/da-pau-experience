/**
 * @file music.h
 * @brief Defines handles for managed music resources.
 */

#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

/**
 * @brief Identifies a music resource managed by the audio manager.
 */
typedef struct {
    uint32_t index; /**< Slot containing the resource. */
    uint32_t generation; /**< Slot generation used to reject stale handles. */
} MusicHandle;

/** @brief Invalid music handle value. */
#define MUSIC_HANDLE_INVALID ((MusicHandle){0, 0})

#endif // MUSIC_H
