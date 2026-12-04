#include "enemy.h"
#include "game.h"
#include "../definition.h"

#include <stdint.h>

void enemy_seedRandom(Context *ctx, uint32_t seed)
{
    ctx->random_state = seed != 0 ? seed : 0x6D2B79F5u;
}

static uint32_t enemy_random(Context *ctx)
{
    uint32_t value = ctx->random_state;

    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;

    if (value == 0)
        value = 0x6D2B79F5u;

    ctx->random_state = value;
    return value;
}

static void enemy_seedMovementRandom(
    Context *ctx,
    Enemy *enemy,
    unsigned enemy_index
)
{
    enemy->random_state = 0xA341316Cu ^
        ((uint32_t)(enemy->x + 1) * 0x9E3779B9u) ^
        ((uint32_t)(enemy->y + 1) * 0x85EBCA6Bu) ^
        ((uint32_t)(ctx->player.x + 1) * 0xC2B2AE35u) ^
        ((uint32_t)(ctx->player.y + 1) * 0x27D4EB2Fu) ^
        ((enemy_index + 1u) * 0x165667B1u) ^
        ctx->explosion_id_counter ^
        enemy_random(ctx);

    if (enemy->random_state == 0)
        enemy->random_state = 0x6D2B79F5u;
}

static uint32_t enemy_movementRandom(Context *ctx, Enemy *enemy)
{
    static const int neighbor_dx[4] = {0, 1, 0, -1};
    static const int neighbor_dy[4] = {-1, 0, 1, 0};
    int tile_x = enemy->x / TILE_SIZE;
    int tile_y = (enemy->y - MAP_OFFSET_Y) / TILE_SIZE;
    uint32_t local_map_state = 2166136261u;
    uint32_t value = enemy->random_state;
    unsigned i;

    for (i = 0; i < 4; i++)
    {
        int x = tile_x + neighbor_dx[i];
        int y = tile_y + neighbor_dy[i];

        if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT)
            continue;

        local_map_state ^= (uint32_t)(unsigned char)ctx->map.tiles[y][x];
        local_map_state *= 16777619u;
    }

    value ^= ((uint32_t)(ctx->player.x + 1) * 0x9E3779B9u);
    value ^= ((uint32_t)(ctx->player.y + 1) * 0x85EBCA6Bu);
    value ^= ((uint32_t)ctx->input << 16);
    value ^= (ctx->bombs_count + 1u) * 0xC2B2AE35u;
    value ^= (ctx->explosions_count + 1u) * 0x27D4EB2Fu;
    value ^= local_map_state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;

    if (value == 0)
        value = 0x6D2B79F5u;

    enemy->random_state = value;
    return value;
}

static int enemy_boxesOverlap(
    int left_a,
    int top_a,
    int right_a,
    int bottom_a,
    int left_b,
    int top_b,
    int right_b,
    int bottom_b
)
{
    return left_a < right_b &&
        right_a > left_b &&
        top_a < bottom_b &&
        bottom_a > top_b;
}

static int enemy_positionIsOccupied(
    const Context *ctx,
    int x,
    int y,
    int avoid_player_proximity
)
{
    int player_dx = x - ctx->player.x;
    int player_dy = y - ctx->player.y;
    int left = x + ENEMY_HITBOX_X;
    int top = y + ENEMY_HITBOX_Y;
    int right = left + ENEMY_HITBOX_WIDTH;
    int bottom = top + ENEMY_HITBOX_HEIGHT;
    int player_left = ctx->player.x + PLAYER_HITBOX_X;
    int player_top = ctx->player.y + PLAYER_HITBOX_Y;
    unsigned i;

    if (player_dx < 0)
        player_dx = -player_dx;
    if (player_dy < 0)
        player_dy = -player_dy;
    if (avoid_player_proximity &&
        player_dx + player_dy < 3 * TILE_SIZE)
        return 1;

    if (enemy_boxesOverlap(
            left,
            top,
            right,
            bottom,
            player_left,
            player_top,
            player_left + PLAYER_HITBOX_WIDTH,
            player_top + PLAYER_HITBOX_HEIGHT))
        return 1;

    for (i = 0; i < ctx->enemies_count; i++)
    {
        const Enemy *other = &ctx->enemies[i];
        int other_left;
        int other_top;

        if (!other->active)
            continue;

        other_left = other->x + ENEMY_HITBOX_X;
        other_top = other->y + ENEMY_HITBOX_Y;
        if (enemy_boxesOverlap(
                left,
                top,
                right,
                bottom,
                other_left,
                other_top,
                other_left + ENEMY_HITBOX_WIDTH,
                other_top + ENEMY_HITBOX_HEIGHT))
            return 1;
    }

    for (i = 0; i < ctx->bombs_count; i++)
    {
        const Bomb *bomb = &ctx->bombs[i];
        if (enemy_boxesOverlap(
                left,
                top,
                right,
                bottom,
                bomb->x,
                bomb->y,
                bomb->x + TILE_SIZE,
                bomb->y + TILE_SIZE))
            return 1;
    }

    return 0;
}

void enemy_init(Context *ctx)
{
    unsigned requested_count = ctx->enemies_count;
    unsigned highest_index = 0;
    unsigned enemy_index;
    unsigned cell_count = MAP_WIDTH * MAP_HEIGHT;

    if (requested_count > MAX_ENEMY_COUNT)
        requested_count = MAX_ENEMY_COUNT;

    for (enemy_index = 0; enemy_index < MAX_ENEMY_COUNT; enemy_index++)
        ctx->enemies[enemy_index].active = 0;

    for (enemy_index = 0; enemy_index < requested_count; enemy_index++)
    {
        Enemy *enemy = &ctx->enemies[enemy_index];
        unsigned eligible_tiles = 0;
        int spawn_x = -1;
        int spawn_y = -1;
        unsigned cell;

        for (cell = 0; cell < cell_count; cell++)
        {
            int x = (int)(cell % MAP_WIDTH) * TILE_SIZE;
            int y = MAP_OFFSET_Y +
                (int)(cell / MAP_WIDTH) * TILE_SIZE;

            if (game_checkEnemyCollision(ctx, enemy, x, y) ||
                enemy_positionIsOccupied(ctx, x, y, 1))
                continue;

            eligible_tiles++;
            if (enemy_random(ctx) % eligible_tiles == 0)
            {
                spawn_x = x;
                spawn_y = y;
            }
        }

        if (spawn_x < 0)
            continue;

        enemy->x = spawn_x;
        enemy->y = spawn_y;
        enemy->direction = (EnemyDirection)(enemy_random(ctx) % 4u);
        enemy->frame = 0;
        enemy->move_timer = 0;
        enemy->protected_explosion_id = 0;
        enemy->active = 1;
        enemy_seedMovementRandom(ctx, enemy, enemy_index);
        highest_index = enemy_index + 1u;
    }

    ctx->enemies_count = highest_index;
}

/* Converte uma direção em deslocamento. */
static void enemy_getMovement(
    const Context *ctx,
    EnemyDirection direction,
    int *dx,
    int *dy
)
{
    int speed = ctx->stage >= 2u
        ? ENEMY_STAGE_2_SPEED
        : ENEMY_SPEED;

    *dx = 0;
    *dy = 0;

    switch (direction)
    {
        case ENEMY_UP:
            *dy = -speed;
            break;

        case ENEMY_DOWN:
            *dy = speed;
            break;

        case ENEMY_LEFT:
            *dx = -speed;
            break;

        case ENEMY_RIGHT:
            *dx = speed;
            break;
    }
}

/* Tenta movimentar o inimigo em uma direção. */
static int enemy_tryMove(
    Context *ctx,
    Enemy *enemy,
    EnemyDirection direction
)
{
    int dx;
    int dy;

    enemy_getMovement(ctx, direction, &dx, &dy);

    if (game_checkEnemyCollision(
            ctx,
            enemy,
            enemy->x + dx,
            enemy->y + dy))
    {
        return 0;
    }

    enemy->x += dx;
    enemy->y += dy;
    enemy->direction = direction;

    return 1;
}

static int enemy_isAtTile(const Enemy *enemy)
{
    return enemy->x % TILE_SIZE == 0 &&
        (enemy->y - MAP_OFFSET_Y) % TILE_SIZE == 0;
}

static EnemyDirection enemy_oppositeDirection(EnemyDirection direction)
{
    switch (direction)
    {
        case ENEMY_UP: return ENEMY_DOWN;
        case ENEMY_DOWN: return ENEMY_UP;
        case ENEMY_LEFT: return ENEMY_RIGHT;
        case ENEMY_RIGHT: return ENEMY_LEFT;
    }

    return ENEMY_UP;
}

static int enemy_isHorizontal(EnemyDirection direction)
{
    return direction == ENEMY_LEFT || direction == ENEMY_RIGHT;
}

static int enemy_canMoveOneTile(
    Context *ctx,
    Enemy *enemy,
    EnemyDirection direction
)
{
    int dx;
    int dy;

    enemy_getMovement(ctx, direction, &dx, &dy);
    dx = (dx < 0) ? -TILE_SIZE : (dx > 0) ? TILE_SIZE : 0;
    dy = (dy < 0) ? -TILE_SIZE : (dy > 0) ? TILE_SIZE : 0;

    return !game_checkEnemyCollision(
        ctx,
        enemy,
        enemy->x + dx,
        enemy->y + dy
    );
}

static int enemy_tileIsBlocked(
    const Context *ctx,
    int tile_x,
    int tile_y
)
{
    unsigned i;
    char tile;

    if (tile_x < 0 || tile_x >= MAP_WIDTH ||
        tile_y < 0 || tile_y >= MAP_HEIGHT)
        return 1;

    tile = ctx->map.tiles[tile_y][tile_x];
    if (tile == 'W' || tile == 'S' || tile == 'B')
        return 1;

    for (i = 0; i < ctx->bombs_count; i++)
    {
        const Bomb *bomb = &ctx->bombs[i];

        if (bomb->x / TILE_SIZE == tile_x &&
            (bomb->y - MAP_OFFSET_Y) / TILE_SIZE == tile_y)
            return 1;
    }

    return 0;
}

static int enemy_lineIsClear(
    const Context *ctx,
    int start_x,
    int start_y,
    int end_x,
    int end_y
)
{
    int step;
    int position;

    if (start_y == end_y && start_x != end_x)
    {
        step = end_x > start_x ? 1 : -1;
        for (position = start_x + step; ; position += step)
        {
            if (enemy_tileIsBlocked(ctx, position, start_y))
                return 0;
            if (position == end_x)
                return 1;
        }
    }

    if (start_x == end_x && start_y != end_y)
    {
        step = end_y > start_y ? 1 : -1;
        for (position = start_y + step; ; position += step)
        {
            if (enemy_tileIsBlocked(ctx, start_x, position))
                return 0;
            if (position == end_y)
                return 1;
        }
    }

    return 0;
}

static void enemy_getPlayerTile(
    const Context *ctx,
    int *tile_x,
    int *tile_y
)
{
    *tile_x = (ctx->player.x + CHAR_WIDTH / 2) / TILE_SIZE;
    *tile_y = (
        ctx->player.y +
        PLAYER_HITBOX_Y +
        PLAYER_HITBOX_HEIGHT / 2 -
        MAP_OFFSET_Y
    ) / TILE_SIZE;
}

static int enemy_getAlignedChaseDirection(
    const Context *ctx,
    const Enemy *enemy,
    EnemyDirection *direction
)
{
    int enemy_x = enemy->x / TILE_SIZE;
    int enemy_y = (enemy->y - MAP_OFFSET_Y) / TILE_SIZE;
    int player_x;
    int player_y;

    enemy_getPlayerTile(ctx, &player_x, &player_y);

    if (enemy_y == player_y && enemy_x != player_x &&
        enemy_lineIsClear(ctx, enemy_x, enemy_y, player_x, player_y))
    {
        *direction = player_x < enemy_x ? ENEMY_LEFT : ENEMY_RIGHT;
        return 1;
    }

    if (enemy_x == player_x && enemy_y != player_y &&
        enemy_lineIsClear(ctx, enemy_x, enemy_y, player_x, player_y))
    {
        *direction = player_y < enemy_y ? ENEMY_UP : ENEMY_DOWN;
        return 1;
    }

    return 0;
}

static int enemy_getNearbyChaseDirection(
    Context *ctx,
    Enemy *enemy,
    const EnemyDirection *options,
    unsigned option_count,
    EnemyDirection *direction
)
{
    EnemyDirection chase_options[4];
    unsigned chase_count = 0;
    int enemy_x = enemy->x / TILE_SIZE;
    int enemy_y = (enemy->y - MAP_OFFSET_Y) / TILE_SIZE;
    int player_x;
    int player_y;
    int distance_x;
    int distance_y;
    unsigned i;

    enemy_getPlayerTile(ctx, &player_x, &player_y);
    distance_x = player_x - enemy_x;
    distance_y = player_y - enemy_y;

    if (distance_x < 0) distance_x = -distance_x;
    if (distance_y < 0) distance_y = -distance_y;
    if ((unsigned)(distance_x + distance_y) > ONIL_CHASE_RANGE_TILES)
        return 0;

    for (i = 0; i < option_count; i++)
    {
        int next_x = enemy_x;
        int next_y = enemy_y;
        int next_distance_x;
        int next_distance_y;
        unsigned j;

        switch (options[i])
        {
            case ENEMY_UP: next_y--; break;
            case ENEMY_DOWN: next_y++; break;
            case ENEMY_LEFT: next_x--; break;
            case ENEMY_RIGHT: next_x++; break;
        }

        next_distance_x = player_x - next_x;
        next_distance_y = player_y - next_y;
        if (next_distance_x < 0) next_distance_x = -next_distance_x;
        if (next_distance_y < 0) next_distance_y = -next_distance_y;

        if (next_distance_x + next_distance_y >= distance_x + distance_y)
            continue;

        for (j = 0; j < chase_count; j++)
        {
            if (chase_options[j] == options[i])
                break;
        }
        if (j == chase_count)
            chase_options[chase_count++] = options[i];
    }

    if (chase_count == 0)
        return 0;

    *direction = chase_options[
        enemy_movementRandom(ctx, enemy) % chase_count];
    return 1;
}

/* Escolhe aleatoriamente uma saída livre, invertendo apenas em becos sem saída. */
static void enemy_changeDirection(Context *ctx, Enemy *enemy)
{
    EnemyDirection reverse =
        enemy_oppositeDirection(enemy->direction);
    EnemyDirection options[4];
    unsigned option_count = 0;
    unsigned i;

    for (i = 0; i < 4; i++)
    {
        EnemyDirection direction = (EnemyDirection)i;

        if (enemy_canMoveOneTile(ctx, enemy, direction))
            options[option_count++] = direction;
    }

    if (option_count == 0)
        return;

    if (ctx->stage >= 2u)
    {
        EnemyDirection chase_direction;
        int has_chase = enemy_getAlignedChaseDirection(
            ctx,
            enemy,
            &chase_direction);

        if (!has_chase)
        {
            has_chase = enemy_getNearbyChaseDirection(
                ctx,
                enemy,
                options,
                option_count,
                &chase_direction);
        }

        if (has_chase)
        {
            for (i = 0; i < option_count; i++)
            {
                if (options[i] == chase_direction)
                {
                    enemy->direction = chase_direction;
                    enemy->move_timer = ENEMY_TURN_MIN +
                        enemy_movementRandom(ctx, enemy) %
                        (ENEMY_TURN_MAX - ENEMY_TURN_MIN + 1u);
                    return;
                }
            }
        }
    }

    if (option_count > 1)
    {
        unsigned kept = 0;

        for (i = 0; i < option_count; i++)
        {
            if (options[i] != reverse)
                options[kept++] = options[i];
        }

        option_count = kept;
    }

    {
        EnemyDirection perpendicular_options[2];
        unsigned perpendicular_count = 0;
        int current_is_horizontal = enemy_isHorizontal(enemy->direction);

        for (i = 0; i < option_count; i++)
        {
            if (enemy_isHorizontal(options[i]) != current_is_horizontal)
                perpendicular_options[perpendicular_count++] = options[i];
        }

        if (perpendicular_count > 0)
        {
            enemy->direction = perpendicular_options[
                enemy_movementRandom(ctx, enemy) % perpendicular_count];
            enemy->move_timer = ENEMY_TURN_MIN +
                enemy_movementRandom(ctx, enemy) %
                (ENEMY_TURN_MAX - ENEMY_TURN_MIN + 1u);
            return;
        }
    }

    if (ctx->stage >= 2u && option_count > 1)
    {
        EnemyDirection turns[3];
        unsigned turn_count = 0;

        for (i = 0; i < option_count; i++)
        {
            if (options[i] != enemy->direction)
                turns[turn_count++] = options[i];
        }

        if (turn_count > 0 && enemy_movementRandom(ctx, enemy) % 4u != 0)
        {
            enemy->direction =
                turns[enemy_movementRandom(ctx, enemy) % turn_count];
        }
        else
        {
            enemy->direction =
                options[enemy_movementRandom(ctx, enemy) % option_count];
        }
    }
    else
    {
        enemy->direction =
            options[enemy_movementRandom(ctx, enemy) % option_count];
    }

    enemy->move_timer = ENEMY_TURN_MIN +
        enemy_movementRandom(ctx, enemy) %
        (ENEMY_TURN_MAX - ENEMY_TURN_MIN + 1u);
}

int enemy_spawnFromDoor(Context *ctx, int door_x, int door_y)
{
    unsigned enemy_index;
    unsigned start_direction = enemy_random(ctx) % 4u;
    unsigned radius;

    for (enemy_index = 0; enemy_index < MAX_ENEMY_COUNT; enemy_index++)
    {
        Enemy *enemy = &ctx->enemies[enemy_index];
        int spawn_x;
        int spawn_y;

        if (enemy->active)
            continue;

        enemy->direction =
            (EnemyDirection)(enemy_random(ctx) % 4u);

        for (radius = 0; radius <= 2; radius++)
        {
            unsigned direction_index;

            if (radius == 0)
            {
                spawn_x = door_x * TILE_SIZE;
                spawn_y = MAP_OFFSET_Y + door_y * TILE_SIZE;
                if (!game_checkEnemyCollision(
                        ctx,
                        enemy,
                        spawn_x,
                        spawn_y) &&
                    !enemy_positionIsOccupied(ctx, spawn_x, spawn_y, 0))
                {
                    enemy->x = spawn_x;
                    enemy->y = spawn_y;
                    goto enemy_spawned;
                }
                continue;
            }

            for (direction_index = 0; direction_index < 4; direction_index++)
            {
                EnemyDirection direction = (EnemyDirection)(
                    (start_direction + direction_index) % 4u);
                int tile_x = door_x;
                int tile_y = door_y;

                switch (direction)
                {
                    case ENEMY_UP: tile_y -= (int)radius; break;
                    case ENEMY_DOWN: tile_y += (int)radius; break;
                    case ENEMY_LEFT: tile_x -= (int)radius; break;
                    case ENEMY_RIGHT: tile_x += (int)radius; break;
                }

                spawn_x = tile_x * TILE_SIZE;
                spawn_y = MAP_OFFSET_Y + tile_y * TILE_SIZE;
                if (game_checkEnemyCollision(
                        ctx,
                        enemy,
                        spawn_x,
                        spawn_y) ||
                        enemy_positionIsOccupied(ctx, spawn_x, spawn_y, 0))
                    continue;

                enemy->x = spawn_x;
                enemy->y = spawn_y;
                enemy->direction = direction;
                goto enemy_spawned;
            }
        }

        continue;

enemy_spawned:
        enemy->move_timer = 1;
        enemy->frame = 0;
        enemy->protected_explosion_id = 0;
        enemy->active = 1;
        enemy_seedMovementRandom(ctx, enemy, enemy_index);
        if (enemy_index >= ctx->enemies_count)
            ctx->enemies_count = enemy_index + 1u;
        return (int)enemy_index;
    }

    return -1;
}

/* Verifica se o jogador e o monstro estão se tocando. */
static int enemy_checkPlayerCollision(
    Context *ctx,
    Enemy *enemy
)
{
    int player_left =
        ctx->player.x + PLAYER_HITBOX_X;

    int player_right =
        player_left + PLAYER_HITBOX_WIDTH;

    int player_top =
        ctx->player.y + PLAYER_HITBOX_Y;

    int player_bottom =
        player_top + PLAYER_HITBOX_HEIGHT;

    int enemy_left =
        enemy->x + ENEMY_HITBOX_X;

    int enemy_right =
        enemy_left + ENEMY_HITBOX_WIDTH;

    int enemy_top =
        enemy->y + ENEMY_HITBOX_Y;

    int enemy_bottom =
        enemy_top + ENEMY_HITBOX_HEIGHT;

    return (
        player_left < enemy_right &&
        player_right > enemy_left &&
        player_top < enemy_bottom &&
        player_bottom > enemy_top
    );
}

/* Atualiza todos os monstros. */
void enemy_tick(Context *ctx)
{
    unsigned i;

    if (ctx->state != GAME_STATE_PLAYING)
        return;

    for (i = 0; i < ctx->enemies_count; i++)
    {
        Enemy *enemy = &ctx->enemies[i];

        if (!enemy->active)
            continue;

        if (enemy_isAtTile(enemy))
        {
            if (enemy->move_timer == 0 ||
                !enemy_canMoveOneTile(ctx, enemy, enemy->direction))
                enemy_changeDirection(ctx, enemy);
            else
                enemy->move_timer--;
        }

        if (!enemy_tryMove(ctx, enemy, enemy->direction))
        {
            if (enemy_isAtTile(enemy))
                enemy_changeDirection(ctx, enemy);
        }

        /* Verifica contato com o jogador. */
        if (enemy_checkPlayerCollision(ctx, enemy))
        {
            game_killPlayer(ctx);
            return;
        }
    }
}