#ifndef ARKANOID_RENDER_H
#define ARKANOID_RENDER_H

#include "game.h"

int render_start(void);
void render_draw(const game_t *game, const config_t *cfg);
void render_stop(void);

#endif
