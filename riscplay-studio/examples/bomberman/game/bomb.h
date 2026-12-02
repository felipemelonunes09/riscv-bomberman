
#ifndef BOMB_RISCPLAY_GAME_H
#define BOMB_RISCPLAY_GAME_H
#include "../context.h"

void bomb_init(Bomb* bomb);
void bomb_tick(Context* ctx, Bomb* bomb);

#endif