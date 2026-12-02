#include "bomb.h"
#include "assets.h"
#include "context.h"
#include "definition.h"
#include "explosion.h"

void bomb_init(Bomb* bomb)
{
    bomb->asset = ASSET_PLACEABLE_BOMB_1;
    bomb->timer = 0;
}


void bomb_tick(Context* ctx, Bomb* bomb)
{
    unsigned frame;

    bomb->timer += FRAME_TIME_MS;

    if (bomb->timer >= BOMB_EXPLOSION_TIME)
    {
        unsigned index = (unsigned)(bomb - ctx->bombs);

        if (ctx->explosions_count < MAX_EXPLOSION_COUNT)
        {
            explosion_init(&ctx->explosions[ctx->explosions_count], bomb);
            ctx->explosions_count++;
        }

        ctx->bombs_count--;

        if (index != ctx->bombs_count)
        {
            Bomb* last_bomb = &ctx->bombs[ctx->bombs_count];

            ctx->bombs[index].x = last_bomb->x;
            ctx->bombs[index].y = last_bomb->y;
            ctx->bombs[index].timer = last_bomb->timer;
            ctx->bombs[index].countdown = last_bomb->countdown;
            ctx->bombs[index].asset = last_bomb->asset;
        }

        return;
    }

    frame = ((unsigned)bomb->timer / BOMB_ANIMATION_FRAME_MS) % BOMB_ANIMATION_FRAME_COUNT;
    bomb->asset = (PlaceableAsset)(ASSET_PLACEABLE_BOMB_1 + frame);
}
