/// @file
/// @brief Arkanoid jatekallapot-tipusok es jateklogika interfesz.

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
    bool bricks[MAX_BRICK_ROWS][BRICK_COLS];
    int bricks_left;
    int lives;
    int score;
} game_t;

/// @brief Inicializalja a jatek kezdoallapotat.
void game_init(game_t *game, const config_t *cfg);
/// @brief Feldolgoz egy vezerloparancsot.
bool game_command(game_t *game, const config_t *cfg, char command);
/// @brief Lepteti a labdat es kezeli az utkozeseket.
bool game_step(game_t *game, const config_t *cfg);
/// @brief Ellenorzi, hogy van-e tegla a megadott koordinatan.
bool game_has_brick(const game_t *game, const config_t *cfg, int x, int y);

#endif
