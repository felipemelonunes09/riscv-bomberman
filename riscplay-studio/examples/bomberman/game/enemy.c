#include "enemy.h"
#include "game.h"
#include "../definition.h"

#include <stdint.h>

typedef enum {
    ENEMY_UP,
    ENEMY_DOWN,
    ENEMY_LEFT,
    ENEMY_RIGHT
} EnemyDirection;

typedef struct {
    int x;
    int y;
    EnemyDirection direction;
    int speed;
    int active;
} Enemy;

/* Gerador simples de números pseudoaleatórios.
 * Não depende da biblioteca padrão.
 */
static uint32_t random_state = 0x12345678u;

static uint32_t enemy_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;

    return random_state;
}

/* Converte uma direção em deslocamento. */
static void enemy_getMovement(
    EnemyDirection direction,
    int *dx,
    int *dy
)
{
    *dx = 0;
    *dy = 0;

    switch (direction)
    {
        case ENEMY_UP:
            *dy = -ENEMY_SPEED;
            break;

        case ENEMY_DOWN:
            *dy = ENEMY_SPEED;
            break;

        case ENEMY_LEFT:
            *dx = -ENEMY_SPEED;
            break;

        case ENEMY_RIGHT:
            *dx = ENEMY_SPEED;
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

    enemy_getMovement(direction, &dx, &dy);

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

/* Escolhe uma direção possível aleatoriamente. */
static void enemy_changeDirection(Context *ctx, Enemy *enemy)
{
    unsigned start = enemy_random() % 4u;
    unsigned i;

    for (i = 0; i < 4; i++)
    {
        EnemyDirection direction =
            (EnemyDirection)((start + i) % 4u);

        if (enemy_tryMove(ctx, enemy, direction))
        {
            enemy->move_timer =
                ENEMY_TURN_MIN +
                enemy_random() %
                (ENEMY_TURN_MAX - ENEMY_TURN_MIN + 1u);

            return;
        }
    }

    /* Nenhuma direção disponível. */
    enemy->move_timer = 1;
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

        /* Escolhe uma direção quando o tempo acaba. */
        if (enemy->move_timer == 0)
        {
            enemy->direction =
                (EnemyDirection)(enemy_random() % 4u);

            enemy->move_timer =
                ENEMY_TURN_MIN +
                enemy_random() %
                (ENEMY_TURN_MAX - ENEMY_TURN_MIN + 1u);
        }

        /* Tenta seguir na direção atual. */
        if (!enemy_tryMove(ctx, enemy, enemy->direction))
        {
            /* Se encontrou obstáculo, tenta outra direção. */
            enemy->move_timer = 0;
            enemy_changeDirection(ctx, enemy);
        }

        if (enemy->move_timer > 0)
            enemy->move_timer--;

        /* Verifica contato com o jogador. */
        if (enemy_checkPlayerCollision(ctx, enemy))
        {
            ctx->state = GAME_STATE_GAME_OVER;
            return;
        }
    }
}