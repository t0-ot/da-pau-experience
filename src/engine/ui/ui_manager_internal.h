#ifndef UI_MANAGER_INTERNAL_H
#define UI_MANAGER_INTERNAL_H

#include <stddef.h>

#include "engine/ui/ui_manager.h"
#include "engine/core/game_input.h"

typedef struct AssetManager AssetManager;

/* UIManager lifecycle */
UIManager *ui_manager_create(AssetManager *assets);
void ui_manager_destroy(UIManager *ui);

/* UI frame lifecycle: session-only */
void ui_manager_begin_frame(UIManager *ui, const GameInput *input, float delta_time, size_t frame_count);
void ui_manager_end_frame(UIManager *ui);
void ui_manager_draw(UIManager *ui);

#endif // UI_MANAGER_INTERNAL_H
