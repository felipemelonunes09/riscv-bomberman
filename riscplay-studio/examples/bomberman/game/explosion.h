#ifndef EXPLOSION_RISCPLAY_GAME_H
#define EXPLOSION_RISCPLAY_GAME_H
#include "../context.h"
#include "render.h"

void explosion_init(Explosion* explosion, const Bomb* bomb);
int explosion_tick(Explosion* explosion);
unsigned explosion_getRender(const Explosion* explosion, RenderItem *output, unsigned capacity);

#endif
