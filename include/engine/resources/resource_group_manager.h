/**
 * @file resource_group_manager.h
 * @brief Declares resource-group handles and lifecycle operations.
 */

#ifndef RESOURCE_GROUP_MANAGER_H
#define RESOURCE_GROUP_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Opaque manager that owns resource-group lifetimes.
 */
typedef struct ResourceGroupManager ResourceGroupManager;

/**
 * @brief Identifies a group whose resources share a cleanup lifetime.
 */
typedef struct {
    uint32_t index; /**< Slot containing the group. */
    uint32_t generation; /**< Slot generation used to reject stale handles. */
} ResourceGroupHandle;

/** @brief Invalid resource-group handle value. */
#define RESOURCE_GROUP_INVALID ((ResourceGroupHandle){0, 0})

/**
 * @brief Creates a resource group.
 * @param manager Resource-group manager.
 * @return A valid group handle, or RESOURCE_GROUP_INVALID on failure.
 */
ResourceGroupHandle resource_group_manager_create_group(
    ResourceGroupManager *manager
);

/**
 * @brief Destroys a group and notifies registered resource managers.
 * @param manager Resource-group manager.
 * @param group Group to destroy.
 * @return true if the handle identified an active group; otherwise false.
 */
bool resource_group_manager_destroy_group(ResourceGroupManager *manager, ResourceGroupHandle group);

#endif
