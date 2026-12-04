#ifndef EXPLOSION_RISCPLAY_GAME_H
#define EXPLOSION_RISCPLAY_GAME_H
#include "../context.h"
#include "render.h"

void explosion_init(Context *ctx, Explosion *explosion, const Bomb *bomb);
int explosion_tick(Explosion* explosion);
void explosion_applyDamage(Context *ctx, const Explosion *explosion);
unsigned explosion_getRender(const Explosion* explosion, RenderItem *output, unsigned capacity);

#endif
