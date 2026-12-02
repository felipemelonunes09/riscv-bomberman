#include "context.h"
#include <game/map.h>

static Context context;

Context* context_create(void) {

    context.player.x = 152;
    context.player.y = 72;

    context.player.asset = ASSET_PLAYER_IDLE;

    context.player.facing = 1;
    context.player.direction = 2;
    context.player.frame = 0;
    context.player.moving = 0;

    map_init(&context.map);

    return &context;
}