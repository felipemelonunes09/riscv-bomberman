#include "context.h"

static Context context;

Context* context_create(void) {
    unsigned enemy_index;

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
    context.title_frame_counter = 0;
    context.stage = 1;
    context.random_state = 0x6D2B79F5u;
    context.camera_x = 0;
    context.camera_y = 0;
    context.explosion_id_counter = 0;

    context.state = GAME_STATE_TITLE;
    context.enemies_count = 0;
    for (enemy_index = 0; enemy_index < MAX_ENEMY_COUNT; enemy_index++)
        context.enemies[enemy_index].active = 0;

    return &context;
}
