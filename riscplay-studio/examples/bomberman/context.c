#include "context.h"
#include <game/map.h>
#include <game/enemy.h>

static Context context;

Context* context_create(void) {

    context.player.x = TILE_SIZE;
    context.player.y = MAP_OFFSET_Y + TILE_SIZE;

    context.player.asset = ASSET_PLAYER_IDLE;

    context.player.facing = 1;
    context.player.direction = 2;
    context.player.frame = 0;
    context.player.moving = 0;
    context.player.bomb_cooldown = 0;

    context.bombs_count = 0;
    context.explosions_count = 0;
    context.input = 0;
    context.state_timer = 0;
    context.camera_x = 0;
    context.camera_y = 0;
    context.explosion_id_counter = 0;
    context.victory_wait_for_release = 0;

    map_init(&context.map);

    context.state = GAME_STATE_STAGE_INTRO;
    context.enemies_count = MAX_ENEMY_COUNT;
    enemy_init(&context);

    return &context;
}
