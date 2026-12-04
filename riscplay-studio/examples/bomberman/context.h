#ifndef CONTEXT_RISCPLAY_GAME_H
#define CONTEXT_RISCPLAY_GAME_H

#include "assets.h"
#include "definition.h"
#include <stdint.h>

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

typedef enum {
    ENEMY_UP,
    ENEMY_DOWN,
    ENEMY_LEFT,
    ENEMY_RIGHT
} EnemyDirection;

typedef struct {
    int x;
    int y;
    int escape_target_x;
    int escape_target_y;
    EnemyDirection direction;
    unsigned frame;
    unsigned move_timer;
    unsigned bomb_cooldown;
    unsigned escaping;
    unsigned active;
    unsigned protected_explosion_id;
    uint32_t random_state;
} Enemy;

typedef struct {
    int x;
    int y;
    int owner;
    unsigned timer;
    int countdown;
    PlaceableAsset asset;
} Bomb;

typedef struct {
    int x;
    int y;
    unsigned timer;
    unsigned id;
    unsigned up;
    unsigned down;
    unsigned left;
    unsigned right;
    unsigned door_revealed_at_start;
    unsigned door_penalty_triggered;
    PlaceableAsset asset;
} Explosion;

typedef struct {
    char tiles[MAP_HEIGHT][MAP_WIDTH];
    unsigned stage;
    int exit_x;
    int exit_y;
    unsigned exit_revealed;
} Map;

typedef struct {
    Map map;
    Character player;
    Enemy enemies[MAX_ENEMY_COUNT];
    Bomb bombs[MAX_BOMB_COUNT];
    Explosion explosions[MAX_EXPLOSION_COUNT];
    GameState state;
    uint16_t input;
    unsigned state_timer;
    unsigned title_frame_counter;
    unsigned stage;
    uint32_t random_state;
    unsigned explosion_id_counter;
    int camera_x;
    int camera_y;
    unsigned bombs_count;
    unsigned explosions_count;
    unsigned enemies_count;
} Context;


Context* context_create(void);

#endif
