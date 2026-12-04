#ifndef MAP_RISCPLAY_GAME_H
#define MAP_RISCPLAY_GAME_H

#include "../context.h"
#include "render.h"

void map_init(Map *map, unsigned stage, uint32_t *random_state);

unsigned map_getRender(
    const Map *map,
    RenderItem *output,
    unsigned capacity,
    int camera_x,
    int camera_y
);

#endif
