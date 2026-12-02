#ifndef  GAME_RISCPLAY_GAME_H
#define GAME_RISCPLAY_GAME_H

#include "../context.h"
#include "render.h"


const RenderItem* game_getRender(Context* ctx, unsigned* count);
void game_tick(Context* ctx);

#endif