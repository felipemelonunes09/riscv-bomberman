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