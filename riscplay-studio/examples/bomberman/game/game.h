#ifndef GAME_RISCPLAY_GAME_H
#define GAME_RISCPLAY_GAME_H

#include "../context.h"
#include "render.h"

const RenderItem* game_getRender(Context* ctx, unsigned* count);

void game_tick(Context* ctx);

int game_checkCollision(
    Context *ctx,
    Character *character,
    int x,
    int y
);

int game_checkEnemyCollision(
    Context *ctx,
    Enemy *enemy,
    int x,
    int y
);

void game_killPlayer(Context *ctx);

#endif