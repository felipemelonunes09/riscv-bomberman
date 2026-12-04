#include "map.h"
#include "../assets.h"
#include "../definition.h"

#define MAP_STAGE_1_BRICK_CHANCE_PERCENT 35u
#define MAP_STAGE_2_BRICK_CHANCE_PERCENT 42u

static uint32_t map_random(uint32_t *random_state)
{
    uint32_t value = *random_state;

    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    if (value == 0)
        value = 0x6D2B79F5u;

    *random_state = value;
    return value;
}

static void map_reserveEnemySpawnTiles(Map *map)
{
    int tile_x = MAP_WIDTH - 3;
    int tile_y = 1 + ((int)STAGE_2_ENEMY_COUNT - 1) * 2 + 1;
    int x;
    int y;

    for (y = 1; y <= tile_y; y++)
    {
        for (x = tile_x - 2; x <= tile_x + 1; x++)
            map->tiles[y][x] = 'G';
    }
}

static TileAsset map_tileToAsset(const Map *map, char tile)
{
    if (map->stage >= 2u)
    {
        switch (tile) {
            case 'B': return ASSET_TILE_BRICK_STAGE_2;
            case 'W': return ASSET_TILE_WALL_STAGE_2;
            case 'S': return ASSET_TILE_STONE_STAGE_2;
            case 'G':
            default:
                return ASSET_TILE_GRASS_STAGE_2;
        }
    }

    switch (tile) {
        case 'B': return ASSET_TILE_BRICK;
        case 'W': return ASSET_TILE_WALL;
        case 'S': return ASSET_TILE_STONE;
        case 'G': 
        default:
            return ASSET_TILE_GRASS; 
    }
}

void map_init(Map *map, unsigned stage, uint32_t *random_state)
{
    int x;
    int y;
    unsigned bricks_seen = 0;
    unsigned brick_chance = stage >= 2u
        ? MAP_STAGE_2_BRICK_CHANCE_PERCENT
        : MAP_STAGE_1_BRICK_CHANCE_PERCENT;

    if (map == 0 || random_state == 0) return;
    if (*random_state == 0)
        *random_state = 0x6D2B79F5u;

    map->stage = stage >= 2u ? 2u : 1u;
    map->exit_x = -1;
    map->exit_y = -1;
    map->exit_revealed = 0;

    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
        {
            if (x == 0 || y == 0 ||
                x == MAP_WIDTH - 1 || y == MAP_HEIGHT - 1)
            {
                map->tiles[y][x] = 'W';
            }
            else if (x <= 2 && y <= 2)
            {
                map->tiles[y][x] = 'G';
            }
            else if (
                (map->stage == 1u && x % 2 == 0 && y % 2 == 0) ||
                (map->stage == 2u && x % 2 != 0 && y % 2 != 0))
            {
                map->tiles[y][x] = 'S';
            }
            else if (map_random(random_state) % 100u < brick_chance)
            {
                map->tiles[y][x] = 'B';
            }
            else
            {
                map->tiles[y][x] = 'G';
            }
        }
    }

    map_reserveEnemySpawnTiles(map);

    for (y = 1; y < MAP_HEIGHT - 1; y++)
    {
        for (x = 1; x < MAP_WIDTH - 1; x++)
        {
            if (map->tiles[y][x] != 'B')
                continue;

            bricks_seen++;
            if (map_random(random_state) % bricks_seen == 0)
            {
                map->exit_x = x;
                map->exit_y = y;
            }
        }
    }

    if (map->exit_x < 0)
    {
        for (y = 3; y < MAP_HEIGHT - 1 && map->exit_x < 0; y++)
        {
            for (x = 3; x < MAP_WIDTH - 1; x++)
            {
                if (map->tiles[y][x] == 'G')
                {
                    map->tiles[y][x] = 'B';
                    map->exit_x = x;
                    map->exit_y = y;
                    break;
                }
            }
        }
    }
}

unsigned map_getRender(
    const Map *map,
    RenderItem *output,
    unsigned capacity,
    int camera_x,
    int camera_y
)
{
    unsigned index = 0;
    int start_x = camera_x / TILE_SIZE;
    int start_y = camera_y / TILE_SIZE;
    int view_width = (int)MAP_VIEW_WIDTH_TILES;
    int view_height = (int)MAP_VIEW_HEIGHT_TILES;
    int x;
    int y;

    if (map == 0 || output == 0 || camera_x < 0 || camera_y < 0)
        return 0;

    for (y = start_y; y < start_y + view_height && y < MAP_HEIGHT; y++)
    {
        for (x = start_x; x < start_x + view_width && x < MAP_WIDTH; x++)
        {
            if (index >= capacity) return index;

            TileAsset asset_id = map_tileToAsset(map, map->tiles[y][x]);

            output[index].asset = &tile_assets[asset_id];
            output[index].x     = (x - start_x) * TILE_SIZE;
            output[index].y     = MAP_OFFSET_Y + (y - start_y) * TILE_SIZE;
            
            index++;
        }
    }

    return index;
}
