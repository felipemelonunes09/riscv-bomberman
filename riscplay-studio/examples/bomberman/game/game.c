#include "game.h"
#include "game/render.h"
#include "map.h"
#include "bomb.h"
#include "explosion.h"
#include "assets.h"
#include "../context.h"
#include "../definition.h"
#include "bomberman_audio.h"
#include <stdint.h>
#include "enemy.h"

static RenderItem render_queue[MAX_RENDER_ITEMS];
static unsigned layer_index = 0;


static int add_renderQueue(const RenderItem *item)
{
    if (layer_index >= MAX_RENDER_ITEMS)
        return 0;

    render_queue[layer_index].asset = item->asset;
    render_queue[layer_index].x = item->x;
    render_queue[layer_index].y = item->y;
    layer_index++;

    return 1;
}

static void game_updateCamera(Context *ctx)
{
    int view_height = SCREEN_H - MAP_OFFSET_Y;
    int max_camera_x = MAP_WIDTH * TILE_SIZE - SCREEN_W;
    int max_camera_y = MAP_HEIGHT * TILE_SIZE - view_height;
    int desired_x =
        ctx->player.x + CHAR_WIDTH / 2 - SCREEN_W / 2;
    int desired_y =
        ctx->player.y - MAP_OFFSET_Y + CHAR_HEIGHT / 2 - view_height / 2;

    if (desired_x < 0) desired_x = 0;
    if (desired_x > max_camera_x) desired_x = max_camera_x;
    if (desired_y < 0) desired_y = 0;
    if (desired_y > max_camera_y) desired_y = max_camera_y;

    ctx->camera_x = desired_x / TILE_SIZE * TILE_SIZE;
    ctx->camera_y = desired_y / TILE_SIZE * TILE_SIZE;
}

static int game_boxOverlapsBomb(
    int x,
    int y,
    int hitbox_x,
    int hitbox_y,
    int hitbox_width,
    int hitbox_height,
    const Bomb *bomb
)
{
    int left = x + hitbox_x;
    int top = y + hitbox_y;

    return left < bomb->x + TILE_SIZE &&
        left + hitbox_width > bomb->x &&
        top < bomb->y + TILE_SIZE &&
        top + hitbox_height > bomb->y;
}

static int game_distanceFromBombCenter(
    int x,
    int y,
    int hitbox_x,
    int hitbox_y,
    int hitbox_width,
    int hitbox_height,
    const Bomb *bomb
)
{
    int dx = x + hitbox_x + hitbox_width / 2 -
        (bomb->x + TILE_SIZE / 2);
    int dy = y + hitbox_y + hitbox_height / 2 -
        (bomb->y + TILE_SIZE / 2);

    return dx * dx + dy * dy;
}

void game_renderPlayer(Context *ctx)
{
    RenderItem player_render;
    int screen_x = ctx->player.x - ctx->camera_x;
    int screen_y = ctx->player.y - ctx->camera_y;

    if (screen_x < 0 || screen_y < MAP_OFFSET_Y ||
        screen_x + CHAR_WIDTH > SCREEN_W ||
        screen_y + CHAR_HEIGHT > SCREEN_H)
        return;

    player_render.asset = &assets[ctx->player.asset];
    player_render.x = screen_x;
    player_render.y = screen_y;
    add_renderQueue(&player_render);
}

void game_renderEnemies(Context *ctx)
{
    RenderItem enemy_render;
    unsigned i;

    for (i = 0; i < ctx->enemies_count; i++)
    {
        if (!ctx->enemies[i].active)
            continue;

        enemy_render.x = ctx->enemies[i].x - ctx->camera_x;
        enemy_render.y = ctx->enemies[i].y - ctx->camera_y;
        if (enemy_render.x < 0 || enemy_render.y < MAP_OFFSET_Y ||
            enemy_render.x + ENEMY_WIDTH > SCREEN_W ||
            enemy_render.y + ENEMY_HEIGHT > SCREEN_H)
            continue;

        enemy_render.asset = &enemy_assets[ASSET_ENEMY_PURPLE];
        add_renderQueue(&enemy_render);
    }
}

void game_renderMap(Context *ctx)
{
    unsigned capacity;

    if (layer_index >= MAX_RENDER_ITEMS) return;

    capacity = MAX_RENDER_ITEMS - layer_index;
    layer_index += map_getRender(
        &ctx->map,
        &render_queue[layer_index],
        capacity,
        ctx->camera_x,
        ctx->camera_y
    );
}

void game_renderPlaceables(Context *ctx)
{
    RenderItem render_item;
    unsigned i;

    if (ctx->map.exit_revealed)
    {
        int door_x = ctx->map.exit_x * TILE_SIZE - ctx->camera_x;
        int door_y = MAP_OFFSET_Y +
            ctx->map.exit_y * TILE_SIZE - ctx->camera_y;

        if (door_x >= 0 && door_x + TILE_SIZE <= SCREEN_W &&
            door_y >= MAP_OFFSET_Y && door_y + TILE_SIZE <= SCREEN_H)
        {
            render_item.asset = &ui_assets[ASSET_UI_EXIT_DOOR];
            render_item.x = door_x;
            render_item.y = door_y;
            add_renderQueue(&render_item);
        }
    }

    for (i = 0; i < ctx->bombs_count; i++)
    {
        render_item.asset  = &placeable_assets[ctx->bombs[i].asset];
        render_item.x      = ctx->bombs[i].x - ctx->camera_x;
        render_item.y      = ctx->bombs[i].y - ctx->camera_y;
        if (render_item.x < 0 || render_item.y < MAP_OFFSET_Y ||
            render_item.x + TILE_SIZE > SCREEN_W ||
            render_item.y + TILE_SIZE > SCREEN_H)
            continue;

        add_renderQueue(&render_item);
    }

    for (i = 0; i < ctx->explosions_count; i++)
    {
        unsigned capacity;
        unsigned rendered;
        unsigned visible = 0;
        unsigned j;

        if (layer_index >= MAX_RENDER_ITEMS) return;

        capacity = MAX_RENDER_ITEMS - layer_index;
        rendered = explosion_getRender(
            &ctx->explosions[i],
            &render_queue[layer_index],
            capacity
        );

        for (j = 0; j < rendered; j++)
        {
            RenderItem item = render_queue[layer_index + j];

            item.x -= ctx->camera_x;
            item.y -= ctx->camera_y;
            if (item.x + TILE_SIZE <= 0 ||
                item.y + TILE_SIZE <= MAP_OFFSET_Y ||
                item.x >= SCREEN_W ||
                item.y >= SCREEN_H)
                continue;

            if (item.x < 0) item.x = 0;
            if (item.y < MAP_OFFSET_Y) item.y = MAP_OFFSET_Y;
            render_queue[layer_index + visible] = item;
            visible++;
        }

        layer_index += visible;
    }
}

const RenderItem* game_getRender(Context *ctx, unsigned *count)
{
    layer_index = 0;
    
    if (count == 0) return 0;

    *count = 0;

    if (ctx->state == GAME_STATE_STAGE_INTRO ||
        ctx->state == GAME_STATE_VICTORY)
    {
        UIAsset title_asset = ctx->state == GAME_STATE_STAGE_INTRO
            ? ASSET_UI_STAGE_1
            : ASSET_UI_WIN;
        render_queue[layer_index].asset = &ui_assets[title_asset];
        render_queue[layer_index].x =
            (SCREEN_W - ui_assets[title_asset].width) / 2;
        render_queue[layer_index].y =
            (SCREEN_H - ui_assets[title_asset].height) / 2;
        layer_index++;
        *count = layer_index;
        return render_queue;
    }

    game_updateCamera(ctx);
    game_renderMap(ctx);
    game_renderPlaceables(ctx);
    game_renderPlayer(ctx);
    game_renderEnemies(ctx);

    *count = layer_index;
    return render_queue;
}

static int game_checkCollisionBox(
    Context *ctx,
    int x,
    int y,
    int entity_width,
    int entity_height,
    int hitbox_x,
    int hitbox_y,
    int hitbox_width,
    int hitbox_height,
    int player_can_leave_bomb,
    int origin_x,
    int origin_y
)
{
    int left;
    int right;
    int top;
    int bottom;

    int tile_left;
    int tile_right;
    int tile_top;
    int tile_bottom;

    int tile_x;
    int tile_y;
    unsigned i;

    char tile;

    if (x < 0 || x > MAP_WIDTH * TILE_SIZE - entity_width)
        return 1;

    if (y < MAP_OFFSET_Y ||
        y > MAP_OFFSET_Y + MAP_HEIGHT * TILE_SIZE - entity_height)
        return 1;

    left = x + hitbox_x;
    right = left + hitbox_width - 1;

    top = y + hitbox_y;
    bottom = top + hitbox_height - 1;

    if (left < 0 || right >= MAP_WIDTH * TILE_SIZE)
        return 1;

    if (top < MAP_OFFSET_Y ||
        bottom >= MAP_OFFSET_Y + MAP_HEIGHT * TILE_SIZE)
        return 1;

    tile_left = left / TILE_SIZE;
    tile_right = right / TILE_SIZE;

    tile_top = (top - MAP_OFFSET_Y) / TILE_SIZE;
    tile_bottom = (bottom - MAP_OFFSET_Y) / TILE_SIZE;

    for (tile_y = tile_top; tile_y <= tile_bottom; tile_y++)
    {
        for (tile_x = tile_left; tile_x <= tile_right; tile_x++)
        {
            tile = ctx->map.tiles[tile_y][tile_x];

            if (tile == 'W' || tile == 'S' || tile == 'B')
                return 1;
        }
    }

    for (i = 0; i < ctx->bombs_count; i++)
    {
        const Bomb *bomb = &ctx->bombs[i];

        if (player_can_leave_bomb &&
            game_boxOverlapsBomb(
                origin_x,
                origin_y,
                hitbox_x,
                hitbox_y,
                hitbox_width,
                hitbox_height,
                bomb) &&
            game_distanceFromBombCenter(
                x,
                y,
                hitbox_x,
                hitbox_y,
                hitbox_width,
                hitbox_height,
                bomb) >
            game_distanceFromBombCenter(
                origin_x,
                origin_y,
                hitbox_x,
                hitbox_y,
                hitbox_width,
                hitbox_height,
                bomb))
            continue;

        if (left < bomb->x + TILE_SIZE &&
            right >= bomb->x &&
            top < bomb->y + TILE_SIZE &&
            bottom >= bomb->y)
            return 1;
    }

    return 0;
}

/* Colisão do jogador. */
int game_checkCollision(
    Context *ctx,
    Character *character,
    int x,
    int y
)
{
    return game_checkCollisionBox(
        ctx,
        x,
        y,
        CHAR_WIDTH,
        CHAR_HEIGHT,
        PLAYER_HITBOX_X,
        PLAYER_HITBOX_Y,
        PLAYER_HITBOX_WIDTH,
        PLAYER_HITBOX_HEIGHT,
        1,
        character->x,
        character->y
    );
}

/* Colisão dos monstros. */
int game_checkEnemyCollision(
    Context *ctx,
    Enemy *enemy,
    int x,
    int y
)
{
    (void)enemy;

    return game_checkCollisionBox(
        ctx,
        x,
        y,
        ENEMY_WIDTH,
        ENEMY_HEIGHT,
        ENEMY_HITBOX_X,
        ENEMY_HITBOX_Y,
        ENEMY_HITBOX_WIDTH,
        ENEMY_HITBOX_HEIGHT,
        0,
        x,
        y
    );
}

void game_moveCharacter(
    Context *ctx,
    Character *character,
    int dx,
    int dy
)
{
    int moved = 0;

    if (dx < 0)
        character->direction = 1;
    else if (dx > 0)
        character->direction = 2;
    else if (dy < 0)
        character->direction = 3;
    else if (dy > 0)
        character->direction = 4;

    if (dx != 0 &&
        !game_checkCollision(
            ctx,
            character,
            character->x + dx,
            character->y))
    {
        character->x += dx;
        moved = 1;
    }

    if (dy != 0 &&
        !game_checkCollision(
            ctx,
            character,
            character->x,
            character->y + dy))
    {
        character->y += dy;
        moved = 1;
    }

    character->moving = moved;
}


void game_animateCharacter(Character* character) {
    if (character->moving) {
        unsigned animation = (character->frame / 8u) % 3u;
        if (character->direction == 1)
            character->asset = ASSET_CHAR_WALK_LEFT_0 + animation;
        else if (character->direction == 2)
            character->asset = ASSET_CHAR_WALK_RIGHT_0 + animation;
        else if (character->direction == 3)
            character->asset = ASSET_CHAR_WALK_UP_0 + animation;
        else
            character->asset = ASSET_CHAR_WALK_DOWN_0 + animation;
        character->frame++;
        if ((character->frame % 16u) == 0)
            bomberman_audio_walk();
    } else {
        character->frame = 0;
        if (character->direction == 1)
            character->asset = ASSET_CHAR_WALK_LEFT_0;
        else if (character->direction == 2)
            character->asset = ASSET_CHAR_WALK_RIGHT_0;
        else if (character->direction == 3)
            character->asset = ASSET_CHAR_WALK_UP_0;
        else
            character->asset = ASSET_CHAR_WALK_DOWN_0;
    }
}

void game_actionCharacter(Context* ctx, Character* character, int action) {
    int tile_x;
    int tile_y;
    int bomb_x;
    int bomb_y;
    unsigned i;

    if (character->bomb_cooldown > 0) return ;
    if (ctx->bombs_count >= MAX_BOMB_COUNT) return ;

    if (action == 1) {
        tile_x = (character->x + (int)CHAR_WIDTH / 2) / TILE_SIZE;
        tile_y = (
            character->y +
            PLAYER_HITBOX_Y +
            PLAYER_HITBOX_HEIGHT / 2 -
            MAP_OFFSET_Y
        ) / TILE_SIZE;

        if (tile_x < 0 || tile_x >= MAP_WIDTH ||
            tile_y < 0 || tile_y >= MAP_HEIGHT)
            return;

        if (ctx->map.tiles[tile_y][tile_x] == 'W' ||
            ctx->map.tiles[tile_y][tile_x] == 'B' ||
            ctx->map.tiles[tile_y][tile_x] == 'S')
            return;

        bomb_x = tile_x * TILE_SIZE;
        bomb_y = MAP_OFFSET_Y + tile_y * TILE_SIZE;
        for (i = 0; i < ctx->bombs_count; i++)
        {
            if (ctx->bombs[i].x == bomb_x &&
                ctx->bombs[i].y == bomb_y)
                return;
        }

        bomb_init(&ctx->bombs[ctx->bombs_count]);
        ctx->bombs[ctx->bombs_count].x = bomb_x;
        ctx->bombs[ctx->bombs_count].y = bomb_y;
        ctx->bombs_count++;
        character->bomb_cooldown = BOMB_PLACEMENT_COOLDOWN_FRAMES;
        bomberman_audio_place_bomb();
    }
}

void game_playerTick(Context *ctx)
{
    Character *player = &ctx->player;

    uint32_t input = ctx->input;

    int dx = 0;
    int dy = 0;

    if (player->bomb_cooldown > 0)
        player->bomb_cooldown--;

    if (input & (1u << 7))
        dx = -2;
    else if (input & (1u << 5))
        dx = 2;
    else if (input & (1u << 4))
        dy = -2;
    else if (input & (1u << 6))
        dy = 2;

    game_moveCharacter(ctx, player, dx, dy);

    if (input & (1u << 14))
        game_actionCharacter(ctx, player, 1);

    game_animateCharacter(player);
}


void game_placeableTick(Context* ctx)
{
    unsigned i = 0;

    while (i < ctx->explosions_count)
    {
        explosion_applyDamage(ctx, &ctx->explosions[i]);
        if (ctx->state == GAME_STATE_GAME_OVER)
            return;

        if (explosion_tick(&ctx->explosions[i]))
        {
            i++;
            continue;
        }

        ctx->explosions_count--;

        if (i != ctx->explosions_count)
        {
            Explosion *last_explosion =
                &ctx->explosions[ctx->explosions_count];

            ctx->explosions[i].x = last_explosion->x;
            ctx->explosions[i].y = last_explosion->y;
            ctx->explosions[i].timer = last_explosion->timer;
            ctx->explosions[i].id = last_explosion->id;
            ctx->explosions[i].up = last_explosion->up;
            ctx->explosions[i].down = last_explosion->down;
            ctx->explosions[i].left = last_explosion->left;
            ctx->explosions[i].right = last_explosion->right;
            ctx->explosions[i].door_revealed_at_start =
                last_explosion->door_revealed_at_start;
            ctx->explosions[i].door_penalty_triggered =
                last_explosion->door_penalty_triggered;
            ctx->explosions[i].asset = last_explosion->asset;
        }
    }

    i = 0;
    while (i < ctx->bombs_count)
    {
        unsigned bombs_count = ctx->bombs_count;

        bomb_tick(ctx, &ctx->bombs[i]);
        if (ctx->state == GAME_STATE_GAME_OVER)
            return;

        if (ctx->bombs_count == bombs_count) i++;
    }
}

static int game_allEnemiesDefeated(const Context *ctx)
{
    unsigned i;

    for (i = 0; i < ctx->enemies_count; i++)
    {
        if (ctx->enemies[i].active)
            return 0;
    }

    return 1;
}

static int game_playerIsAtExit(const Context *ctx)
{
    int player_tile_x =
        (ctx->player.x + CHAR_WIDTH / 2) / TILE_SIZE;
    int player_tile_y = (
        ctx->player.y +
        PLAYER_HITBOX_Y +
        PLAYER_HITBOX_HEIGHT / 2 -
        MAP_OFFSET_Y
    ) / TILE_SIZE;

    return ctx->map.exit_revealed &&
        player_tile_x == ctx->map.exit_x &&
        player_tile_y == ctx->map.exit_y;
}

void game_tick(Context *ctx)
{
    if (ctx->state == GAME_STATE_STAGE_INTRO)
    {
        ctx->state_timer += FRAME_TIME_MS;
        if (ctx->state_timer >= STAGE_INTRO_DURATION_MS)
        {
            ctx->state = GAME_STATE_PLAYING;
            ctx->state_timer = 0;
        }
        return;
    }

    if (ctx->state == GAME_STATE_VICTORY)
    {
        ctx->state_timer += FRAME_TIME_MS;

        if (ctx->victory_wait_for_release)
        {
            if (ctx->input == 0)
                ctx->victory_wait_for_release = 0;
        }
        else if (ctx->state_timer >= VICTORY_RESTART_INPUT_DELAY_MS &&
            ctx->input != 0)
        {
            context_create();
            bomberman_audio_stage_start();
        }
        return;
    }

    if (ctx->state == GAME_STATE_GAME_OVER)
    {
        if (ctx->player.frame <
            (ASSET_CHAR_DEAD_6 - ASSET_CHAR_DEAD_0 + 1u) * 8u)
        {
            unsigned death_frame = ctx->player.frame / 8u;
            ctx->player.asset =
                (CharacterAsset)(ASSET_CHAR_DEAD_0 + death_frame);
            ctx->player.frame++;
        }

        ctx->state_timer += FRAME_TIME_MS;
        if (ctx->state_timer >= GAME_OVER_SOUND_DELAY_MS &&
            ctx->state_timer - FRAME_TIME_MS < GAME_OVER_SOUND_DELAY_MS)
            bomberman_audio_game_over();

        if (ctx->state_timer >= DEATH_RESTART_DELAY_MS)
        {
            context_create();
            bomberman_audio_stage_start();
        }
        return;
    }

    game_playerTick(ctx);

    enemy_tick(ctx);
    if (ctx->state == GAME_STATE_GAME_OVER)
        return;

    game_placeableTick(ctx);
    if (ctx->state != GAME_STATE_PLAYING)
        return;

    if (game_allEnemiesDefeated(ctx) && game_playerIsAtExit(ctx))
    {
        ctx->state = GAME_STATE_VICTORY;
        ctx->state_timer = 0;
        ctx->victory_wait_for_release = ctx->input != 0;
        bomberman_audio_victory();
    }
}

void game_killPlayer(Context *ctx)
{
    if (ctx->state != GAME_STATE_PLAYING)
        return;

    ctx->state = GAME_STATE_GAME_OVER;
    bomberman_audio_player_death();
    ctx->player.asset = ASSET_CHAR_DEAD_0;
    ctx->player.frame = 0;
    ctx->player.moving = 0;
    ctx->state_timer = 0;
}
