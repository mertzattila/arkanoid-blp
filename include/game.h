#ifndef ARKANOID_GAME_H
#define ARKANOID_GAME_H

#include "config.h"

#define PADDLE_WIDTH 7
#define PADDLE_Y (BOARD_HEIGHT - 2)

typedef enum { READY, RUNNING, PAUSED, WIN, GAME_OVER } game_state_t;

typedef struct {
    game_state_t state;
    int paddle_x;
    int x, y;
    int dx, dy;
    bool bricks[MAX_BRICK_ROWS][MAX_BRICK_COLS];
    int bricks_left;
    int lives;
    int score;
} game_t;

void game_init(game_t *game, const config_t *cfg);
bool game_command(game_t *game, const config_t *cfg, char command);
bool game_step(game_t *game, const config_t *cfg);
bool game_has_brick(const game_t *game, const config_t *cfg, int x, int y);

#endif
