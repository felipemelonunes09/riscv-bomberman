#ifndef EXPLOSION_RISCPLAY_GAME_H
#define EXPLOSION_RISCPLAY_GAME_H
#include "../context.h"
#include "game/render.h"
#include <sys/_intsup.h>

void explosion_init(Bomb* explosion);
void explosion_getRender(const Explosion* explosion, RenderItem *output, unsigned capacity);

#endif
