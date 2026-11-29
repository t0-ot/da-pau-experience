/**
 * @file asset_manager.h
 * @brief Declares texture asset loading and error reporting.
 */

#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "engine/resources/resource_group_manager.h"
#include "engine/assets/texture.h"

/**
 * @brief Opaque manager for texture resources.
 */
typedef struct AssetManager AssetManager;

/**
 * @brief Error codes produced by texture-loading operations.
 */
typedef enum : uint8_t {
    ASSET_ERROR_NONE,
    ASSET_ERROR_INVALID_ARGUMENT,
    ASSET_ERROR_INVALID_GROUP,
    ASSET_ERROR_FILE_NOT_FOUND,
    ASSET_ERROR_OUT_OF_MEMORY,
    ASSET_ERROR_BACKEND
} AssetError;

/**
 * @brief Texture handle and status returned by a load request.
 */
typedef struct {
    TextureHandle handle; /**< Loaded or reused texture; invalid on failure. */
    AssetError error; /**< Failure reason, or ASSET_ERROR_NONE. */
    bool reused; /**< Whether an existing texture resource was reused. */
} TextureLoadResult;

/**
 * @brief Loads a texture into a resource group or reuses its existing entry.
 * @param manager Asset manager.
 * @param group Owning resource group.
 * @param path Texture file path.
 * @return Handle and error details for the load request.
 */
TextureLoadResult asset_manager_load_texture(
    AssetManager *manager,
    ResourceGroupHandle group,
    const char *path
);

#endif // ASSET_MANAGER_H
