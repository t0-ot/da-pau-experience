/**
 * @file texture.h
 * @brief Defines generation-checked texture handles.
 */

#ifndef TEXTURE_H
#define TEXTURE_H

#include <stdint.h>

/**
 * @brief Identifies a texture resource managed by the asset manager.
 */
typedef struct TextureHandle {
    uint32_t index; /**< Slot containing the texture. */
    uint32_t generation; /**< Slot generation used to reject stale handles. */
} TextureHandle;

/** @brief Invalid texture handle value. */
#define TEXTURE_HANDLE_INVALID ((TextureHandle){0, 0})

#endif // TEXTURE_H
