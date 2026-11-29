/**
 * @file frogger_render.h
 * @brief Declares the Frogger scene renderer.
 */

#ifndef FROGGER_RENDER_H_INCLUDED
#define FROGGER_RENDER_H_INCLUDED

typedef struct frogger_runtime frogger_runtime;

/**
 * @brief Draws the current Frogger scene.
 * @param runtime Runtime state to render.
 */
void frogger_render_game(const frogger_runtime *runtime);

#endif // FROGGER_RENDER_H_INCLUDED
