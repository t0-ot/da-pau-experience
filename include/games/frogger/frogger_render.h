#ifndef FROGGER_RENDER_H_INCLUDED
#define FROGGER_RENDER_H_INCLUDED

typedef struct frogger_runtime frogger_runtime;
typedef struct EngineContext EngineContext;

void frogger_render_game(const frogger_runtime *runtime, const EngineContext *engine);

#endif
