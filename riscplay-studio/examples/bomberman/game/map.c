#include "map.h"
#include "../assets.h"
#include "../definition.h"

static const char * const level1_MapTiles[MAP_HEIGHT] = {
    "WWWWWWWWWWWWWWWWWWWW",
    "WGGBGGGGGGBGGGGGGGGW",
    "WGWGWGWGWGWGWBWGWGWW",
    "WGBGGGGGGBGGGGGGBGGW",
    "WGWGWBWGWGWGWGWGWGWW",
    "WBGGGGGGBGGGGGGBGGGW",
    "WGWGWGWGWGWBWGWGWGWW",
    "WGGGGGGBGGGGGGBGGGGW",
    "WGWBWGWGWGWGWGWGWGWW",
    "WGGGGGBGGGGGGBGGGGGW",
    "WWWWWWWWWWWWWWWWWWWW"
};

static TileAsset map_tileToAsset(char tile)
{
    switch (tile) {
        case 'B': return ASSET_TILE_BRICK;
        case 'W': return ASSET_TILE_WALL;
        case 'S': return ASSET_TILE_STONE;
        case 'G': 
        default:
            return ASSET_TILE_GRASS; 
    }
}

void map_init(Map *map)
{
    int x;
    int y;

    if (map ==  0) return ;

    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
            map->tiles[y][x] = level1_MapTiles[y][x];
    }
}

unsigned map_getRender(const Map *map, RenderItem *output, unsigned capacity)
{
    unsigned index = 0;
    int x = 0;
    int y = 0;

    if (map == 0 || output == 0) return 0;

    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
        {
            if (index >= capacity) return index;

            TileAsset asset_id = map_tileToAsset(map->tiles[y][x]);

            output[index].asset = &tile_assets[asset_id];
            output[index].x     = x * TILE_SIZE;
            output[index].y     = MAP_OFFSET_Y + y * TILE_SIZE;
            
            index++;
        }
    }

    return index;
}
