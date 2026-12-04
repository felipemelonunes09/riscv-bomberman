#include "explosion.h"
#include "assets.h"
#include "context.h"
#include "definition.h"
#include "game.h"
#include "../bomberman_audio.h"
#include "enemy.h"

static unsigned explosion_castRay(
    Context *ctx,
    int center_x,
    int center_y,
    int dx,
    int dy
)
{
    unsigned distance;

    for (distance = 1; distance <= BOMB_BLAST_RADIUS_TILES; distance++)
    {
        int tile_x = center_x + (int)distance * dx;
        int tile_y = center_y + (int)distance * dy;
        char tile;

        if (tile_x < 0 || tile_x >= MAP_WIDTH ||
            tile_y < 0 || tile_y >= MAP_HEIGHT)
            return distance - 1u;

        tile = ctx->map.tiles[tile_y][tile_x];
        if (tile == 'W' || tile == 'S')
            return distance - 1u;

        if (tile == 'B')
        {
            ctx->map.tiles[tile_y][tile_x] = 'G';
            if (tile_x == ctx->map.exit_x &&
                tile_y == ctx->map.exit_y)
                ctx->map.exit_revealed = 1;
            return distance;
        }
    }

    return BOMB_BLAST_RADIUS_TILES;
}

static int explosion_containsTile(
    const Explosion *explosion,
    int tile_x,
    int tile_y
)
{
    int center_x = explosion->x / TILE_SIZE;
    int center_y = (explosion->y - MAP_OFFSET_Y) / TILE_SIZE;

    if (tile_y == center_y)
    {
        if ((tile_x <= center_x && center_x - tile_x <= (int)explosion->left) ||
            (tile_x >= center_x && tile_x - center_x <= (int)explosion->right))
            return 1;
    }

    if (tile_x == center_x)
    {
        if ((tile_y <= center_y && center_y - tile_y <= (int)explosion->up) ||
            (tile_y >= center_y && tile_y - center_y <= (int)explosion->down))
            return 1;
    }

    return 0;
}

void explosion_init(Context *ctx, Explosion *explosion, const Bomb *bomb)
{
    int center_x = bomb->x / TILE_SIZE;
    int center_y = (bomb->y - MAP_OFFSET_Y) / TILE_SIZE;
    unsigned i;

    explosion->x = center_x * TILE_SIZE;
    explosion->y = MAP_OFFSET_Y + center_y * TILE_SIZE;
    explosion->timer = 0;
    ctx->explosion_id_counter++;
    if (ctx->explosion_id_counter == 0)
        ctx->explosion_id_counter++;
    explosion->id = ctx->explosion_id_counter;
    explosion->asset = ASSET_PLACEABLE_EXPLOSION_1;
    explosion->door_revealed_at_start = ctx->map.exit_revealed;
    explosion->door_penalty_triggered = 0;

    explosion->up = explosion_castRay(ctx, center_x, center_y, 0, -1);
    explosion->down = explosion_castRay(ctx, center_x, center_y, 0, 1);
    explosion->left = explosion_castRay(ctx, center_x, center_y, -1, 0);
    explosion->right = explosion_castRay(ctx, center_x, center_y, 1, 0);

    for (i = 0; i < ctx->bombs_count; i++)
    {
        Bomb *other = &ctx->bombs[i];
        int tile_x;
        int tile_y;

        if (other == bomb)
            continue;

        tile_x = other->x / TILE_SIZE;
        tile_y = (other->y - MAP_OFFSET_Y) / TILE_SIZE;
        if (explosion_containsTile(explosion, tile_x, tile_y))
            other->timer = BOMB_EXPLOSION_TIME - FRAME_TIME_MS;
    }
}

int explosion_tick(Explosion *explosion)
{
    unsigned frame;

    explosion->timer += FRAME_TIME_MS;

    if (explosion->timer >= EXPLOSION_DURATION_MS) return 0;

    frame = explosion->timer / EXPLOSION_ANIMATION_FRAME_MS;
    explosion->asset = (PlaceableAsset)(ASSET_PLACEABLE_EXPLOSION_1 + frame);

    return 1;
}

static int explosion_hitsBox(
    const Explosion *explosion,
    int left,
    int top,
    int width,
    int height
)
{
    int right = left + width - 1;
    int bottom = top + height - 1;
    int tile_left = left / TILE_SIZE;
    int tile_right = right / TILE_SIZE;
    int tile_top = (top - MAP_OFFSET_Y) / TILE_SIZE;
    int tile_bottom = (bottom - MAP_OFFSET_Y) / TILE_SIZE;
    int tile_x;
    int tile_y;

    for (tile_y = tile_top; tile_y <= tile_bottom; tile_y++)
    {
        for (tile_x = tile_left; tile_x <= tile_right; tile_x++)
        {
            if (explosion_containsTile(explosion, tile_x, tile_y))
                return 1;
        }
    }

    return 0;
}

void explosion_applyDamage(Context *ctx, Explosion *explosion)
{
    unsigned i;
    int enemy_killed = 0;

    if (ctx->state != GAME_STATE_PLAYING)
        return;

    if (explosion_hitsBox(
            explosion,
            ctx->player.x + PLAYER_HITBOX_X,
            ctx->player.y + PLAYER_HITBOX_Y,
            PLAYER_HITBOX_WIDTH,
            PLAYER_HITBOX_HEIGHT))
    {
        game_killPlayer(ctx);
        return;
    }

    for (i = 0; i < ctx->enemies_count; i++)
    {
        Enemy *enemy = &ctx->enemies[i];

        if (enemy->active &&
            enemy->protected_explosion_id != explosion->id &&
            explosion_hitsBox(
                explosion,
                enemy->x + ENEMY_HITBOX_X,
                enemy->y + ENEMY_HITBOX_Y,
                ENEMY_HITBOX_WIDTH,
                ENEMY_HITBOX_HEIGHT))
        {
            enemy->active = 0;
            enemy_killed = 1;
        }
    }

    if (enemy_killed)
        bomberman_audio_enemy_death();

    if (explosion->door_revealed_at_start &&
        !explosion->door_penalty_triggered &&
        explosion_containsTile(
            explosion,
            ctx->map.exit_x,
            ctx->map.exit_y))
    {
        explosion->door_penalty_triggered = 1;
        int spawned_enemy_index = enemy_spawnFromDoor(
            ctx,
            ctx->map.exit_x,
            ctx->map.exit_y);

        if (spawned_enemy_index >= 0)
        {
            ctx->enemies[spawned_enemy_index].protected_explosion_id =
                explosion->id;
        }
    }
}

static void explosion_addRender(
    const Explosion *explosion,
    RenderItem *output,
    unsigned capacity,
    unsigned *count,
    int tile_x,
    int tile_y
)
{
    if (*count >= capacity)
        return;

    output[*count].asset = &placeable_assets[explosion->asset];
    output[*count].x = tile_x * TILE_SIZE - 8;
    output[*count].y = MAP_OFFSET_Y + tile_y * TILE_SIZE - 8;
    (*count)++;
}

unsigned explosion_getRender(
    const Explosion *explosion,
    RenderItem *output,
    unsigned capacity
)
{
    int center_x;
    int center_y;
    unsigned count = 0;
    unsigned distance;

    if (explosion == 0 || output == 0 || capacity == 0)
        return 0;

    center_x = explosion->x / TILE_SIZE;
    center_y = (explosion->y - MAP_OFFSET_Y) / TILE_SIZE;
    explosion_addRender(
        explosion, output, capacity, &count, center_x, center_y);

    for (distance = 1; distance <= explosion->up; distance++)
        explosion_addRender(
            explosion,
            output,
            capacity,
            &count,
            center_x,
            center_y - (int)distance);
    for (distance = 1; distance <= explosion->down; distance++)
        explosion_addRender(
            explosion,
            output,
            capacity,
            &count,
            center_x,
            center_y + (int)distance);
    for (distance = 1; distance <= explosion->left; distance++)
        explosion_addRender(
            explosion,
            output,
            capacity,
            &count,
            center_x - (int)distance,
            center_y);
    for (distance = 1; distance <= explosion->right; distance++)
        explosion_addRender(
            explosion,
            output,
            capacity,
            &count,
            center_x + (int)distance,
            center_y);

    return count;
}
