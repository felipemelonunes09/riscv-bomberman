#include "explosion.h"
#include "assets.h"
#include "context.h"
#include "definition.h"
#include "render.h"

void explosion_init(Explosion* explosion, const Bomb* bomb)
{
    explosion->x = bomb->x;
    explosion->y = bomb->y;
    explosion->radius = 1;
    explosion->timer = 0;
    explosion->asset = ASSET_PLACEABLE_EXPLOSION_1;
}

int explosion_tick(Explosion* explosion)
{
    unsigned frame;

    explosion->timer += FRAME_TIME_MS;

    if (explosion->timer >= EXPLOSION_DURATION_MS) return 0;

    frame = explosion->timer / EXPLOSION_ANIMATION_FRAME_MS;
    explosion->asset = (PlaceableAsset)(ASSET_PLACEABLE_EXPLOSION_1 + frame);

    return 1;
}

unsigned explosion_getRender(const Explosion* explosion, RenderItem *output, unsigned capacity)
{
    int center_offset;

    if (explosion == 0 || output == 0 || capacity == 0) return 0;

    center_offset = (int)(explosion->radius * TILE_SIZE / 2u);

    output[0].asset = &placeable_assets[explosion->asset];
    output[0].x = explosion->x - 1 - center_offset;
    output[0].y = explosion->y + 5 - center_offset;

    return 1;
}
