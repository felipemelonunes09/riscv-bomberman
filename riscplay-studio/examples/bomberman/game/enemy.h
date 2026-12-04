#ifndef ENEMY_RISCPLAY_GAME_H
#define ENEMY_RISCPLAY_GAME_H

#include "../context.h"

void enemy_init(Context *ctx);
void enemy_tick(Context *ctx);
int enemy_spawnFromDoor(Context *ctx, int door_x, int door_y);

#endif