#ifndef CONTEXT_RISCPLAY_GAME_H
#define CONTEXT_RISCPLAY_GAME_H

#include "assets.h"
#include "definition.h"
#include <sys/_intsup.h>

typedef struct {
    int x;
    int y;
    CharacterAsset asset;
    int facing;
    int direction;
    unsigned frame;
    unsigned moving;
    unsigned bomb_cooldown;
} Character;

typedef struct {
    int x;
    int y;
    unsigned timer;
    int countdown;
    PlaceableAsset asset;
} Bomb;

typedef struct {
    int x;
    int y;
    unsigned radius;
    unsigned timer;
    PlaceableAsset asset;
} Explosion;

typedef struct {
    const char * const * tiles;
} Map;

typedef struct {
    Map map;
    Character player;
    Character enemies[3];
    Bomb bombs[MAX_BOMB_COUNT];
    Explosion explosions[MAX_EXPLOSION_COUNT];
    uint16_t input;
    unsigned bombs_count;
    unsigned explosions_count;
} Context;


Context* context_create(void);

#endif
