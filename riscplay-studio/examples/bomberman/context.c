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
    context.player.bomb_cooldown = 0;

    context.bombs_count = 0;
    context.explosions_count = 0;

    map_init(&context.map);

    context.enemies_count = 3;

    context.enemies[0].x = 85;
    context.enemies[0].y = 22;

    context.enemies[1].x = 229;
    context.enemies[1].y = 22;

    context.enemies[2].x = 85;
    context.enemies[2].y = 54;

    for (unsigned i = 0; i < context.enemies_count; i++)
    {
        context.enemies[i].direction = ENEMY_DOWN;
        context.enemies[i].frame = 0;
        context.enemies[i].move_timer = 0;
        context.enemies[i].active = 1;
    }

    context.state = GAME_STATE_PLAYING;

    return &context;
}
