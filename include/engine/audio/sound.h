/**
 * @file sound.h
 * @brief Defines handles for managed sound resources.
 */

#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

/**
 * @brief Identifies a sound resource managed by the audio manager.
 */
typedef struct {
    uint32_t index; /**< Slot containing the resource. */
    uint32_t generation; /**< Slot generation used to reject stale handles. */
} SoundHandle;

/** @brief Invalid sound handle value. */
#define SOUND_HANDLE_INVALID ((SoundHandle){0, 0})

#endif // SOUND_H
