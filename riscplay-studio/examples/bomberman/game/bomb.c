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

        ctx->bombs_count--;

        if (index != ctx->bombs_count) {
            ctx->bombs[index] = ctx->bombs[ctx->bombs_count];
        }

        Explosion* explosion;
        explosion = &explosion_init(bomb);
    }

    if (bomb->timer >= BOMB_EXPLOSION_TIME)
    {
        bomb->asset = ASSET_PLACEABLE_BOMB_4;
        return;
    }

    frame = ((unsigned)bomb->timer / BOMB_ANIMATION_FRAME_MS) % BOMB_ANIMATION_FRAME_COUNT;
    bomb->asset = (PlaceableAsset)(ASSET_PLACEABLE_BOMB_1 + frame);
}
